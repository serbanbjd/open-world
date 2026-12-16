#include "MedievalCharacter.h"

#include "AnimationRuntime.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ChildActorComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "MedievalAssets.h"
#include "MedievalInteractable.h"
#include "MedievalSky.h"
#include "Misc/PackageName.h"
#include "UObject/UnrealType.h"

namespace
{
	const TCHAR* AnimatedCharacterPackage = TEXT("/Game/Blueprints/SandboxCharacter_CMC");
	const TCHAR* AnimatedCharacterClass = TEXT("/Game/Blueprints/SandboxCharacter_CMC.SandboxCharacter_CMC_C");
	const TCHAR* HeroAppearanceClass = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C");
	const FName AppearanceTag(TEXT("VisualOverride"));

	const TCHAR* UnderclothesMaterialPath = TEXT("/Game/Materials/M_MedievalUnderclothes.M_MedievalUnderclothes");
	const FLinearColor HeroTunicColor(0.30f, 0.05f, 0.04f);
	const FLinearColor TrouserColor(0.085f, 0.058f, 0.036f);

	/**
	 * MetaHuman's free outfit is a T-shirt and shorts. Dye them, and draw the body a second time with a material that
	 * only shows sleeves, trousers and shoes, so the person looks fully dressed.
	 */
	void DressMetaHuman(AActor* MetaHuman, const FLinearColor& TunicColor)
	{
		USkeletalMeshComponent* Body = nullptr;
		TInlineComponentArray<USkeletalMeshComponent*> MeshComponents(MetaHuman);
		for (USkeletalMeshComponent* MeshComponent : MeshComponents)
		{
			if (MeshComponent->GetFName() == TEXT("Body"))
			{
				Body = MeshComponent;
			}
			const TArray<FName> SlotNames = MeshComponent->GetMaterialSlotNames();
			for (int32 MaterialIndex = 0; MaterialIndex < SlotNames.Num(); ++MaterialIndex)
			{
				const FString SlotName = SlotNames[MaterialIndex].ToString();
				const bool bIsShirt = SlotName.Contains(TEXT("_Shirt"));
				if (!bIsShirt && !SlotName.Contains(TEXT("_Short")))
				{
					continue;
				}
				if (UMaterialInstanceDynamic* GarmentMaterial = MeshComponent->CreateDynamicMaterialInstance(MaterialIndex))
				{
					// The garment texture brightens the colour, so start darker.
					const FLinearColor GarmentColor = bIsShirt ? TunicColor * 0.4f : TrouserColor;
					GarmentMaterial->SetVectorParameterValue(TEXT("diffuse_color_1"), GarmentColor);
					GarmentMaterial->SetVectorParameterValue(TEXT("diffuse_color_2"), GarmentColor * 0.8f);
				}
			}
		}

		UMaterialInterface* UnderclothesMaterial = LoadObject<UMaterialInterface>(nullptr, UnderclothesMaterialPath);
		USkeletalMesh* BodyMesh = Body ? Body->GetSkeletalMeshAsset() : nullptr;
		if (!UnderclothesMaterial || !BodyMesh)
		{
			return;
		}

		UMaterialInstanceDynamic* BodyUnderclothes = UMaterialInstanceDynamic::Create(UnderclothesMaterial, MetaHuman);
		BodyUnderclothes->SetVectorParameterValue(TEXT("TrouserColor"), TrouserColor);
		const FReferenceSkeleton& Skeleton = BodyMesh->GetRefSkeleton();
		const TPair<const TCHAR*, const TCHAR*> JointParameters[] = {
			{ TEXT("UpperArm"), TEXT("upperarm_l") },
			{ TEXT("Hand"), TEXT("hand_l") },
			{ TEXT("Thigh"), TEXT("thigh_l") },
			{ TEXT("Foot"), TEXT("foot_l") },
		};
		for (const TPair<const TCHAR*, const TCHAR*>& JointParameter : JointParameters)
		{
			const int32 BoneIndex = Skeleton.FindBoneIndex(JointParameter.Value);
			if (BoneIndex == INDEX_NONE)
			{
				return;
			}
			const FVector Joint = FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton, BoneIndex).GetLocation();
			BodyUnderclothes->SetVectorParameterValue(JointParameter.Key, FLinearColor(FMath::Abs(Joint.X), Joint.Y, Joint.Z));
		}

		USkeletalMeshComponent* Underclothes = NewObject<USkeletalMeshComponent>(MetaHuman, TEXT("Underclothes"));
		Underclothes->SetSkeletalMeshAsset(BodyMesh);
		Underclothes->SetupAttachment(Body);
		Underclothes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		for (int32 MaterialIndex = 0; MaterialIndex < Underclothes->GetNumMaterials(); ++MaterialIndex)
		{
			Underclothes->SetMaterial(MaterialIndex, BodyUnderclothes);
		}
		Underclothes->RegisterComponent();
		Underclothes->SetLeaderPoseComponent(Body);
	}

	UChildActorComponent* FindAppearanceComponent(const AActor* Owner)
	{
		return Cast<UChildActorComponent>(Owner->FindComponentByTag(UChildActorComponent::StaticClass(), AppearanceTag));
	}

	UStaticMeshComponent* MakeBodyPart(AMedievalCharacter* Owner, USceneComponent* Parent, const TCHAR* Name, const FVector& Location, const FVector& Scale)
	{
		UStaticMeshComponent* Part = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetRelativeLocation(Location);
		Part->SetRelativeScale3D(Scale);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	}

	UInputAction* MakeAction(UObject* Outer, const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name);
		Action->ValueType = Type;
		return Action;
	}
}

AMedievalCharacter::AMedievalCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->bOrientRotationToMovement = true;
	MoveComp->RotationRate = FRotator(0.f, 540.f, 0.f);
	MoveComp->JumpZVelocity = 560.f;
	MoveComp->AirControl = 0.35f;
	MoveComp->MaxWalkSpeed = WalkSpeed;
	MoveComp->BrakingDecelerationWalking = 2000.f;
	MoveComp->MaxStepHeight = 60.f;
	MoveComp->SetWalkableFloorAngle(50.f);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetRelativeLocation(FVector(0.f, 0.f, 50.f));
	CameraBoom->TargetArmLength = 480.f;
	CameraBoom->SocketOffset = FVector(0.f, 50.f, 40.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 12.f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// A knight made of basic shapes. The capsule's feet are at Z = -96; the front is +X.
	USceneComponent* Capsule = GetCapsuleComponent();
	Torso  = MakeBodyPart(this, Capsule, TEXT("Torso"),  FVector(0.f, 0.f, -28.f),  FVector(0.58f, 0.58f, 1.36f));
	Head   = MakeBodyPart(this, Capsule, TEXT("Head"),   FVector(0.f, 0.f, 62.f),   FVector(0.42f));
	Helmet = MakeBodyPart(this, Capsule, TEXT("Helmet"), FVector(0.f, 0.f, 74.f),   FVector(0.46f, 0.46f, 0.36f));
	Visor  = MakeBodyPart(this, Capsule, TEXT("Visor"),  FVector(19.f, 0.f, 62.f),  FVector(0.08f, 0.3f, 0.06f));
	Cape   = MakeBodyPart(this, Capsule, TEXT("Cape"),   FVector(-31.f, 0.f, -5.f), FVector(0.06f, 0.5f, 1.1f));
	Shield = MakeBodyPart(this, Capsule, TEXT("Shield"), FVector(5.f, -38.f, 0.f),  FVector(0.5f, 0.06f, 0.65f));
	Sword  = MakeBodyPart(this, Capsule, TEXT("Sword"),  FVector(-5.f, 36.f, -10.f), FVector(0.05f, 0.08f, 0.95f));
	Sword->SetRelativeRotation(FRotator(-20.f, 0.f, 0.f));

	GetMesh()->SetVisibility(false);
}

void AMedievalCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (IsAnimated())
	{
		for (UStaticMeshComponent* BodyPart : { Torso.Get(), Head.Get(), Helmet.Get(), Visor.Get(), Cape.Get(), Shield.Get(), Sword.Get() })
		{
			BodyPart->SetVisibility(false);
		}
		GetMesh()->SetVisibility(true);
		return;
	}
	MedievalAssets::Dress(Torso,  EMedievalShape::Cylinder, MedievalColors::ClothBlue);
	MedievalAssets::Dress(Head,   EMedievalShape::Sphere,   MedievalColors::Skin);
	MedievalAssets::Dress(Helmet, EMedievalShape::Sphere,   MedievalColors::Iron);
	MedievalAssets::Dress(Visor,  EMedievalShape::Cube,     MedievalColors::Window);
	MedievalAssets::Dress(Cape,   EMedievalShape::Cube,     MedievalColors::ClothRed);
	MedievalAssets::Dress(Shield, EMedievalShape::Cube,     MedievalColors::Banner);
	MedievalAssets::Dress(Sword,  EMedievalShape::Cube,     MedievalColors::Iron);
}

void AMedievalCharacter::BeginPlay()
{
	Super::BeginPlay();
	SpawnLocation = GetActorLocation();
	if (!IsAnimated())
	{
		GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	}
	else if (IsPlayerControlled())
	{
		if (!SetMetaHumanAppearance(TEXT("Hero"), HeroTunicColor))
		{
			SetAppearance(HeroAppearanceClass);
		}
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
	AddMappingContext();

	ShowMessage(TEXT("Welcome to the valley. Find the village elder near the well."), 10.f);
}

TSubclassOf<AMedievalCharacter> AMedievalCharacter::LoadAnimatedClass()
{
	if (!FPackageName::DoesPackageExist(AnimatedCharacterPackage))
	{
		return nullptr;
	}
	TSubclassOf<AMedievalCharacter> AnimatedClass = LoadClass<AMedievalCharacter>(nullptr, AnimatedCharacterClass);
	if (!AnimatedClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s is not a MedievalCharacter. Run Tools/import_characters.sh again. Using the block character."), AnimatedCharacterPackage);
	}
	return AnimatedClass;
}

bool AMedievalCharacter::IsAnimated() const
{
	return GetMesh() && GetMesh()->GetSkeletalMeshAsset() != nullptr;
}

bool AMedievalCharacter::SetMetaHumanAppearance(const FString& PersonName, const FLinearColor& TunicColor)
{
	if (PersonName.IsEmpty()
		|| !SetAppearance(*FString::Printf(TEXT("/Game/People/%s/BP_%s.BP_%s_C"), *PersonName, *PersonName, *PersonName)))
	{
		return false;
	}
	if (AActor* MetaHuman = GetAppearanceActor())
	{
		DressMetaHuman(MetaHuman, TunicColor);
	}
	return true;
}

bool AMedievalCharacter::SetAppearance(const TCHAR* AppearanceClassPath)
{
	UChildActorComponent* AppearanceComponent = FindAppearanceComponent(this);
	if (!AppearanceComponent || !FPackageName::DoesPackageExist(FPackageName::ObjectPathToPackageName(FString(AppearanceClassPath))))
	{
		return false;
	}
	UClass* AppearanceClass = LoadClass<AActor>(nullptr, AppearanceClassPath);
	if (!AppearanceClass)
	{
		return false;
	}
	AppearanceComponent->SetChildActorClass(AppearanceClass);
	// The hidden base mesh still runs the animation that the appearance copies.
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	GetMesh()->SetVisibility(false, /*bPropagateToChildren=*/false);
	return true;
}

AActor* AMedievalCharacter::GetAppearanceActor() const
{
	const UChildActorComponent* AppearanceComponent = FindAppearanceComponent(this);
	return AppearanceComponent ? AppearanceComponent->GetChildActor() : nullptr;
}

void AMedievalCharacter::SetAnimationInputFlag(const FString& FlagName, bool bValue)
{
	// The state is a Blueprint struct, so its members can only be reached by name. Blueprint adds a suffix to each name.
	const FStructProperty* InputStateProperty = FindFProperty<FStructProperty>(GetClass(), TEXT("CharacterInputState"));
	if (!InputStateProperty)
	{
		return;
	}
	void* InputState = InputStateProperty->ContainerPtrToValuePtr<void>(this);
	for (TFieldIterator<FBoolProperty> FlagIterator(InputStateProperty->Struct); FlagIterator; ++FlagIterator)
	{
		if (FlagIterator->GetName().StartsWith(FlagName + TEXT("_")))
		{
			FlagIterator->SetPropertyValue_InContainer(InputState, bValue);
			return;
		}
	}
}

void AMedievalCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	// The imported Blueprint has cameras of its own. Always use this one, so both bodies play the same.
	FollowCamera->GetCameraView(DeltaTime, OutResult);
}

void AMedievalCharacter::BuildInputAssets()
{
	if (MappingContext)
	{
		return;
	}

	MoveAction     = MakeAction(this, TEXT("IA_Move"), EInputActionValueType::Axis2D);
	LookAction     = MakeAction(this, TEXT("IA_Look"), EInputActionValueType::Axis2D);
	JumpAction     = MakeAction(this, TEXT("IA_Jump"), EInputActionValueType::Boolean);
	SprintAction   = MakeAction(this, TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	InteractAction = MakeAction(this, TEXT("IA_Interact"), EInputActionValueType::Boolean);
	TimeSkipAction = MakeAction(this, TEXT("IA_TimeSkip"), EInputActionValueType::Boolean);

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Medieval"));

	MappingContext->MapKey(InteractAction, EKeys::E);
	MappingContext->MapKey(InteractAction, EKeys::Gamepad_FaceButton_Left);

	MappingContext->MapKey(TimeSkipAction, EKeys::T);

	if (IsAnimated())
	{
		return; // The imported Blueprint brings its own movement keys.
	}

	// WASD into one 2D axis: X = right, Y = forward.
	auto MapMoveKey = [this](const FKey& Key, bool bSwizzle, bool bNegate)
	{
		FEnhancedActionKeyMapping& Mapping = MappingContext->MapKey(MoveAction, Key);
		if (bSwizzle)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(MappingContext)); // default order YXZ
		}
		if (bNegate)
		{
			Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(MappingContext));
		}
	};
	MapMoveKey(EKeys::W, true, false);
	MapMoveKey(EKeys::S, true, true);
	MapMoveKey(EKeys::D, false, false);
	MapMoveKey(EKeys::A, false, true);
	MappingContext->MapKey(MoveAction, EKeys::Gamepad_Left2D);

	MappingContext->MapKey(LookAction, EKeys::Mouse2D);
	MappingContext->MapKey(LookAction, EKeys::Gamepad_Right2D);

	MappingContext->MapKey(JumpAction, EKeys::SpaceBar);
	MappingContext->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);

	MappingContext->MapKey(SprintAction, EKeys::LeftShift);
	MappingContext->MapKey(SprintAction, EKeys::Gamepad_LeftThumbstick);
}

void AMedievalCharacter::AddMappingContext()
{
	BuildInputAssets();
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			// The imported Blueprint adds its own movement keys at priority 0. Ours go first.
			Subsystem->AddMappingContext(MappingContext, 1);
		}
	}
}

void AMedievalCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	if (IsAnimated() && InputComponent)
	{
		// Drops the Blueprint's debug keys (the mouse wheel switches demo cameras). Its movement uses input actions, not keys.
		InputComponent->KeyBindings.Reset();
	}
	AddMappingContext();
}

void AMedievalCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	BuildInputAssets();

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		UE_LOG(LogTemp, Error, TEXT("MedievalPOC needs Enhanced Input. Check Config/DefaultInput.ini."));
		return;
	}

	Input->BindAction(InteractAction, ETriggerEvent::Started, this, &AMedievalCharacter::Interact);
	Input->BindAction(TimeSkipAction, ETriggerEvent::Started, this, &AMedievalCharacter::StartTimeSkip);
	Input->BindAction(TimeSkipAction, ETriggerEvent::Completed, this, &AMedievalCharacter::StopTimeSkip);

	if (IsAnimated())
	{
		return; // The imported Blueprint handles moving, looking, jumping and sprinting.
	}

	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMedievalCharacter::Move);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMedievalCharacter::Look);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input->BindAction(SprintAction, ETriggerEvent::Started, this, &AMedievalCharacter::StartSprint);
	Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &AMedievalCharacter::StopSprint);
}

void AMedievalCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (!Controller)
	{
		return;
	}
	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FRotationMatrix Matrix(YawRotation);
	AddMovementInput(Matrix.GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(Matrix.GetUnitAxis(EAxis::Y), Axis.X);
}

void AMedievalCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(-Axis.Y);
}

void AMedievalCharacter::StartSprint()
{
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void AMedievalCharacter::StopSprint()
{
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AMedievalCharacter::Interact()
{
	if (AMedievalInteractable* Target = FocusedInteractable.Get())
	{
		Target->Interact(this);
	}
}

void AMedievalCharacter::SetSkyTimeScale(float Scale)
{
	for (TActorIterator<AMedievalSky> It(GetWorld()); It; ++It)
	{
		It->SetTimeScale(Scale);
	}
}

void AMedievalCharacter::StartTimeSkip()
{
	SetSkyTimeScale(40.f);
}

void AMedievalCharacter::StopTimeSkip()
{
	SetSkyTimeScale(1.f);
}

void AMedievalCharacter::ShowMessage(const FString& Text, float Duration)
{
	FHudMessage& Msg = Messages.AddDefaulted_GetRef();
	Msg.Text = Text;
	Msg.TimeLeft = Duration;
	while (Messages.Num() > 6)
	{
		Messages.RemoveAt(0);
	}
}

void AMedievalCharacter::AddGold(int32 Amount)
{
	Gold += Amount;
}

void AMedievalCharacter::SetQuestStage(EQuestStage NewStage)
{
	QuestStage = NewStage;
}

void AMedievalCharacter::UpdateFocus()
{
	FVector ViewDir = GetControlRotation().Vector();
	ViewDir.Z = 0.f;
	ViewDir = ViewDir.GetSafeNormal();

	AMedievalInteractable* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	const FVector MyLoc = GetActorLocation();

	for (TActorIterator<AMedievalInteractable> It(GetWorld()); It; ++It)
	{
		AMedievalInteractable* Candidate = *It;
		if (!IsValid(Candidate) || !Candidate->CanInteract(this))
		{
			continue;
		}
		const FVector To = Candidate->GetInteractLocation() - MyLoc;
		const float Dist = (float)To.Size();
		if (Dist > Candidate->InteractRadius)
		{
			continue;
		}
		const float Facing = (float)FVector::DotProduct(FVector(To.X, To.Y, 0.f).GetSafeNormal(), ViewDir);
		if (Dist > 120.f && Facing < 0.2f)
		{
			continue;
		}
		const float Score = Dist * (1.5f - Facing);
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Candidate;
		}
	}
	FocusedInteractable = Best;
}

void AMedievalCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	for (int32 i = Messages.Num() - 1; i >= 0; --i)
	{
		Messages[i].TimeLeft -= DeltaSeconds;
		if (Messages[i].TimeLeft <= 0.f)
		{
			Messages.RemoveAt(i);
		}
	}

	if (IsLocallyControlled())
	{
		UpdateFocus();
	}

	// Safety net in case the player ever falls through the world.
	if (GetActorLocation().Z < -30000.f)
	{
		SetActorLocation(SpawnLocation);
		GetCharacterMovement()->Velocity = FVector::ZeroVector;
		ShowMessage(TEXT("You wake up back in the village."));
	}
}
