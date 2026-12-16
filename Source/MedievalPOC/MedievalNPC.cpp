#include "MedievalNPC.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MedievalAssets.h"
#include "MedievalCharacter.h"
#include "MedievalWorldLayout.h"
#include "Navigation/PathFollowingComponent.h"

namespace
{
	constexpr float NPCHalfHeight = 90.f;
	constexpr float NPCWalkSpeed = 110.f;
	constexpr int32 QuestReward = 100;

	/** A villager who is not walking looks at the player inside this distance, in cm. */
	constexpr float LookAtPlayerDistance = 500.f;

	const TCHAR* ManAppearanceClass = TEXT("/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan_C");
	const TCHAR* WomanAppearanceClass = TEXT("/Game/Blueprints/RetargetedCharacters/BP_Echo.BP_Echo_C");
	const TCHAR* ClothMaterialPath = TEXT("/Game/Materials/M_MedievalCloth.M_MedievalCloth");

	const FLinearColor Linen(0.55f, 0.47f, 0.35f);
	const FLinearColor Leather(0.11f, 0.06f, 0.03f);

	/** Swap a garment's material for our recoloured one, keeping its folds and seams. */
	void DyeGarment(UMeshComponent* Garment, int32 MaterialIndex, UMaterialInterface* ClothMaterial,
		const FLinearColor& DyeColor, const FLinearColor& PlainColor, float DyeBrightness, bool bDyeEverything)
	{
		UMaterialInterface* OriginalMaterial = Garment->GetMaterial(MaterialIndex);
		UTexture* ColorTexture = nullptr;
		UTexture* NormalTexture = nullptr;
		if (!OriginalMaterial
			|| !(OriginalMaterial->GetTextureParameterValue(FName(TEXT("BaseColor")), ColorTexture)
				|| OriginalMaterial->GetTextureParameterValue(FName(TEXT("Albedo")), ColorTexture)))
		{
			return;
		}
		UMaterialInstanceDynamic* DyedMaterial = UMaterialInstanceDynamic::Create(ClothMaterial, Garment);
		DyedMaterial->SetTextureParameterValue(TEXT("GarmentColor"), ColorTexture);
		if (OriginalMaterial->GetTextureParameterValue(FName(TEXT("Normal")), NormalTexture))
		{
			DyedMaterial->SetTextureParameterValue(TEXT("GarmentNormal"), NormalTexture);
		}
		DyedMaterial->SetVectorParameterValue(TEXT("DyeColor"), DyeColor);
		DyedMaterial->SetVectorParameterValue(TEXT("PlainColor"), PlainColor);
		DyedMaterial->SetScalarParameterValue(TEXT("DyeBrightness"), DyeBrightness);
		DyedMaterial->SetScalarParameterValue(TEXT("DyeEverything"), bDyeEverything ? 1.f : 0.f);
		Garment->SetMaterial(MaterialIndex, DyedMaterial);
	}
}

AMedievalNPC::AMedievalNPC()
{
	PrimaryActorTick.bCanEverTick = true;
	InteractRadius = 320.f;

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->InitCapsuleSize(40.f, NPCHalfHeight);
	Capsule->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	SetRootComponent(Capsule);

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Capsule);
	Body->SetRelativeLocation(FVector(0.f, 0.f, -30.f));
	Body->SetRelativeScale3D(FVector(0.55f, 0.55f, 1.2f));

	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Head->SetupAttachment(Capsule);
	Head->SetRelativeLocation(FVector(0.f, 0.f, 52.f));
	Head->SetRelativeScale3D(FVector(0.4f));

	Hat = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Hat"));
	Hat->SetupAttachment(Capsule);
	Hat->SetRelativeLocation(FVector(0.f, 0.f, 84.f));
	Hat->SetRelativeScale3D(FVector(0.5f, 0.5f, 0.4f));

	Prop = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Prop"));
	Prop->SetupAttachment(Capsule);
	Prop->SetRelativeLocation(FVector(15.f, 38.f, 10.f));
	Prop->SetRelativeScale3D(FVector(0.08f, 0.08f, 2.2f));

	PropTip = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PropTip"));
	PropTip->SetupAttachment(Capsule);
	PropTip->SetRelativeLocation(FVector(15.f, 38.f, 130.f));
	PropTip->SetRelativeScale3D(FVector(0.12f, 0.12f, 0.3f));
}

void AMedievalNPC::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	MedievalAssets::Dress(Body, EMedievalShape::Cylinder, ClothesColor);
	MedievalAssets::Dress(Head, EMedievalShape::Sphere, MedievalColors::Skin);

	switch (NPCRole)
	{
	case ENPCRole::Guard:
		MedievalAssets::Dress(Hat, EMedievalShape::Sphere, MedievalColors::Iron);
		Hat->SetRelativeLocation(FVector(0.f, 0.f, 62.f));
		Hat->SetRelativeScale3D(FVector(0.44f, 0.44f, 0.3f));
		MedievalAssets::Dress(Prop, EMedievalShape::Cylinder, MedievalColors::Timber);
		MedievalAssets::Dress(PropTip, EMedievalShape::Cone, MedievalColors::Iron);
		break;
	case ENPCRole::Elder:
		MedievalAssets::Dress(Hat, EMedievalShape::Cone, HatColor);
		MedievalAssets::Dress(Prop, EMedievalShape::Cylinder, MedievalColors::Timber);
		Prop->SetRelativeScale3D(FVector(0.07f, 0.07f, 1.9f));
		PropTip->SetVisibility(false);
		break;
	default:
		MedievalAssets::Dress(Hat, EMedievalShape::Cone, HatColor);
		Prop->SetVisibility(false);
		PropTip->SetVisibility(false);
		break;
	}
}

void AMedievalNPC::BeginPlay()
{
	Super::BeginPlay();
	Rng.Initialize(RandomSeed);
	if (WanderCenter.IsZero())
	{
		WanderCenter = GetActorLocation();
	}
	WanderTarget = FVector2D(GetActorLocation());
	WaitTime = Rng.FRandRange(0.f, 3.f);
	HomeYaw = (float)GetActorRotation().Yaw;
	SpawnAnimatedBody();
}

void AMedievalNPC::SpawnAnimatedBody()
{
	TSubclassOf<AMedievalCharacter> AnimatedClass = AMedievalCharacter::LoadAnimatedClass();
	if (!AnimatedClass)
	{
		return;
	}

	AnimatedBody = GetWorld()->SpawnActorDeferred<AMedievalCharacter>(AnimatedClass, GetActorTransform(), this, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!AnimatedBody)
	{
		return;
	}
	AnimatedBody->AutoPossessPlayer = EAutoReceiveInput::Disabled;
	AnimatedBody->AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AnimatedBody->AIControllerClass = AAIController::StaticClass();
	AnimatedBody->FinishSpawning(GetActorTransform());
	if (!AnimatedBody->SetMetaHumanAppearance(PersonName, ClothesColor))
	{
		AnimatedBody->SetAppearance(bIsWoman ? WomanAppearanceClass : ManAppearanceClass);
	}
	DressAnimatedBody();
	// The animation system predicts the path ahead from acceleration, so walk with it instead of setting velocity directly.
	AnimatedBody->GetCharacterMovement()->GetNavMovementProperties()->bUseAccelerationForPaths = true;
	if (AController* BodyController = AnimatedBody->GetController())
	{
		BodyController->SetControlRotation(FRotator(0.f, HomeYaw, 0.f));
	}
	StopWalking();

	// This actor stays as the thing the player talks to. It follows the body around.
	for (UStaticMeshComponent* BlockPart : { Body.Get(), Head.Get(), Hat.Get(), Prop.Get(), PropTip.Get() })
	{
		BlockPart->SetVisibility(false);
		BlockPart->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AttachToActor(AnimatedBody, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
}

void AMedievalNPC::DressAnimatedBody()
{
	AActor* Appearance = AnimatedBody->GetAppearanceActor();
	UMaterialInterface* ClothMaterial = LoadObject<UMaterialInterface>(nullptr, ClothMaterialPath);
	if (!Appearance || !ClothMaterial)
	{
		return;
	}

	TInlineComponentArray<USkeletalMeshComponent*> MeshComponents(Appearance);
	for (USkeletalMeshComponent* MeshComponent : MeshComponents)
	{
		// The man is made of separate garments.
		const FString ComponentName = MeshComponent->GetName();
		if (ComponentName == TEXT("Torso"))
		{
			DyeGarment(MeshComponent, 0, ClothMaterial, ClothesColor, Linen, 3.f, false);
		}
		else if (ComponentName == TEXT("Legs"))
		{
			DyeGarment(MeshComponent, 0, ClothMaterial, MedievalColors::ClothBrown, MedievalColors::ClothBrown * 6.f, 3.f, false);
		}
		else if (ComponentName == TEXT("Feet"))
		{
			DyeGarment(MeshComponent, 0, ClothMaterial, Leather, Leather, 3.f, false);
		}

		// The woman is one mesh with a material for each garment.
		const TArray<FName> SlotNames = MeshComponent->GetMaterialSlotNames();
		for (int32 MaterialIndex = 0; MaterialIndex < SlotNames.Num(); ++MaterialIndex)
		{
			const FName SlotName = SlotNames[MaterialIndex];
			if (SlotName == TEXT("M_Shirt") || SlotName == TEXT("M_Skirt") || SlotName == TEXT("M_Scarf") || SlotName == TEXT("M_ScarfEnd"))
			{
				const bool bIsScarf = SlotName.ToString().StartsWith(TEXT("M_Scarf"));
				DyeGarment(MeshComponent, MaterialIndex, ClothMaterial, bIsScarf ? HatColor : ClothesColor, Linen, 4.f, true);
			}
			else if (SlotName == TEXT("M_Hair_Cards"))
			{
				UMaterialInstanceDynamic* HairMaterial = MeshComponent->CreateDynamicMaterialInstance(MaterialIndex);
				HairMaterial->SetVectorParameterValue(TEXT("RootColor"), HairColor * 0.6f);
				HairMaterial->SetVectorParameterValue(TEXT("MidColor"), HairColor);
				HairMaterial->SetVectorParameterValue(TEXT("TipColor"), HairColor * 1.2f);
				HairMaterial->SetVectorParameterValue(TEXT("ColorStraitions"), HairColor * 0.8f);
			}
		}
	}
}

void AMedievalNPC::StartWalking()
{
	bIsWalking = true;
	AnimatedBody->SetAnimationInputFlag(TEXT("WantsToWalk"), true);
	AnimatedBody->SetAnimationInputFlag(TEXT("WantsToStrafe"), false);
}

void AMedievalNPC::StopWalking()
{
	// "Strafe" makes the body face where its controller looks: the head and shoulders turn first, then the feet step round.
	bIsWalking = false;
	AnimatedBody->SetAnimationInputFlag(TEXT("WantsToWalk"), true);
	AnimatedBody->SetAnimationInputFlag(TEXT("WantsToStrafe"), true);
}

void AMedievalNPC::TickAnimatedBody(float DeltaSeconds)
{
	AAIController* BodyController = Cast<AAIController>(AnimatedBody->GetController());
	if (!BodyController)
	{
		return;
	}

	const bool bIsTalking = TalkTime > 0.f;
	if (bIsTalking)
	{
		TalkTime -= DeltaSeconds;
		if (bIsWalking)
		{
			BodyController->StopMovement();
			StopWalking();
			WaitTime = Rng.FRandRange(1.f, 3.f);
		}
	}

	if (bIsWalking)
	{
		if (BodyController->GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			UE_LOG(LogTemp, Verbose, TEXT("%s stops at %s"), *DisplayName, *AnimatedBody->GetActorLocation().ToCompactString());
			HomeYaw = (float)AnimatedBody->GetActorRotation().Yaw;
			StopWalking();
			WaitTime = Rng.FRandRange(2.f, 7.f);
		}
		return;
	}

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	const bool bLooksAtPlayer = PlayerPawn
		&& (bIsTalking || FVector::Dist(PlayerPawn->GetActorLocation(), AnimatedBody->GetActorLocation()) < LookAtPlayerDistance);
	if (bLooksAtPlayer)
	{
		BodyController->SetFocus(PlayerPawn);
	}
	else
	{
		BodyController->ClearFocus(EAIFocusPriority::Gameplay);
		BodyController->SetControlRotation(FRotator(0.f, HomeYaw, 0.f));
	}

	if (bIsTalking || !bWanders)
	{
		return;
	}
	WaitTime -= DeltaSeconds;
	if (WaitTime > 0.f)
	{
		return;
	}

	PickNewTarget();
	const FVector Destination(WanderTarget.X, WanderTarget.Y, MedievalWorld::GetHeight((float)WanderTarget.X, (float)WanderTarget.Y));
	BodyController->ClearFocus(EAIFocusPriority::Gameplay);
	const EPathFollowingRequestResult::Type MoveResult = BodyController->MoveToLocation(Destination, /*AcceptanceRadius=*/60.f,
		/*bStopOnOverlap=*/true, /*bUsePathfinding=*/true, /*bProjectDestinationToNavigation=*/true, /*bCanStrafe=*/false);
	UE_LOG(LogTemp, Verbose, TEXT("%s at %s sets off for %s: %s"), *DisplayName, *AnimatedBody->GetActorLocation().ToCompactString(),
		*Destination.ToCompactString(), MoveResult == EPathFollowingRequestResult::RequestSuccessful ? TEXT("walking") : TEXT("no path"));
	if (MoveResult == EPathFollowingRequestResult::RequestSuccessful)
	{
		StartWalking();
	}
	else
	{
		WaitTime = 1.f; // Inside a building, or the navigation mesh is not built yet. Try somewhere else soon.
	}
}

FString AMedievalNPC::GetPrompt(const AMedievalCharacter* By) const
{
	return FString::Printf(TEXT("Talk to %s"), *DisplayName);
}

void AMedievalNPC::SayLine(AMedievalCharacter* By, const FString& Line)
{
	By->ShowMessage(FString::Printf(TEXT("%s: \"%s\""), *DisplayName, *Line), 8.f);
}

void AMedievalNPC::Interact(AMedievalCharacter* By)
{
	if (!By)
	{
		return;
	}
	TalkingTo = By;
	TalkTime = 4.f;

	if (NPCRole == ENPCRole::Elder)
	{
		switch (By->GetQuestStage())
		{
		case EQuestStage::NotStarted:
			SayLine(By, TEXT("A traveller! Since the storms drove the lord away, the old castle on the hill stands empty. Our Sunstone was left inside the keep."));
			SayLine(By, TEXT("Follow the road north-east to the castle and bring the Sunstone home. You will be paid for your trouble."));
			By->SetQuestStage(EQuestStage::FindRelic);
			break;
		case EQuestStage::FindRelic:
			SayLine(By, TEXT("The castle is north-east along the road. The guard at the gate will tell you how to get in."));
			break;
		case EQuestStage::ReturnRelic:
			SayLine(By, TEXT("The Sunstone! You have done the village a great service. Take this, with our thanks."));
			By->AddGold(QuestReward);
			By->ShowMessage(FString::Printf(TEXT("Quest complete: +%d gold."), QuestReward), 8.f);
			By->SetQuestStage(EQuestStage::Complete);
			break;
		case EQuestStage::Complete:
			SayLine(By, TEXT("The fields feel warmer already. Rest here whenever you like, friend."));
			break;
		}
		return;
	}

	if (Lines.Num() > 0)
	{
		SayLine(By, Lines[LineIndex % Lines.Num()]);
		++LineIndex;
	}
}

void AMedievalNPC::PickNewTarget()
{
	const float Angle = Rng.FRandRange(0.f, 2.f * PI);
	const float Radius = Rng.FRandRange(0.f, WanderRadius);
	WanderTarget = FVector2D(WanderCenter) + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius;
}

void AMedievalNPC::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (AnimatedBody)
	{
		TickAnimatedBody(DeltaSeconds);
	}
	else
	{
		TickBlockBody(DeltaSeconds);
	}
}

void AMedievalNPC::TickBlockBody(float DeltaSeconds)
{
	// Turn to face the player while talking.
	if (TalkTime > 0.f)
	{
		TalkTime -= DeltaSeconds;
		if (AMedievalCharacter* Other = TalkingTo.Get())
		{
			FVector ToPlayer = Other->GetActorLocation() - GetActorLocation();
			ToPlayer.Z = 0.f;
			if (!ToPlayer.IsNearlyZero())
			{
				SetActorRotation(FMath::RInterpTo(GetActorRotation(), ToPlayer.Rotation(), DeltaSeconds, 6.f));
			}
		}
		return;
	}

	if (!bWanders)
	{
		return;
	}

	if (WaitTime > 0.f)
	{
		WaitTime -= DeltaSeconds;
		return;
	}

	const FVector Loc = GetActorLocation();
	const FVector2D Pos(Loc);
	const FVector2D ToTarget = WanderTarget - Pos;
	if (ToTarget.Size() < 40.f)
	{
		PickNewTarget();
		WaitTime = Rng.FRandRange(2.f, 7.f);
		return;
	}

	const FVector2D Dir = ToTarget.GetSafeNormal();
	const FVector2D NewPos = Pos + Dir * FMath::Min(NPCWalkSpeed * DeltaSeconds, (float)ToTarget.Size());
	const float GroundZ = MedievalWorld::GetHeight((float)NewPos.X, (float)NewPos.Y);
	SetActorLocation(FVector(NewPos.X, NewPos.Y, GroundZ + NPCHalfHeight));

	const FRotator Facing = FVector(Dir.X, Dir.Y, 0.f).Rotation();
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), Facing, DeltaSeconds, 5.f));
}
