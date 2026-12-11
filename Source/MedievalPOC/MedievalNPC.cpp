#include "MedievalNPC.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MedievalAssets.h"
#include "MedievalCharacter.h"
#include "MedievalWorldLayout.h"

namespace
{
	constexpr float NPCHalfHeight = 90.f;
	constexpr float NPCWalkSpeed = 110.f;
	constexpr int32 QuestReward = 100;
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
