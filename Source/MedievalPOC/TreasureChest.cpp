#include "TreasureChest.h"

#include "Components/StaticMeshComponent.h"
#include "MedievalAssets.h"
#include "MedievalCharacter.h"

ATreasureChest::ATreasureChest()
{
	PrimaryActorTick.bCanEverTick = true;
	InteractRadius = 230.f;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
	Base->SetupAttachment(Root);
	Base->SetRelativeLocation(FVector(0.f, 0.f, 25.f));
	Base->SetRelativeScale3D(FVector(0.9f, 0.6f, 0.5f));

	Band = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Band"));
	Band->SetupAttachment(Root);
	Band->SetRelativeLocation(FVector(0.f, 0.f, 25.f));
	Band->SetRelativeScale3D(FVector(0.94f, 0.12f, 0.52f));

	// The lid hinges on the back edge (-X); the front of the chest faces +X.
	LidPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LidPivot"));
	LidPivot->SetupAttachment(Root);
	LidPivot->SetRelativeLocation(FVector(-45.f, 0.f, 50.f));

	Lid = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Lid"));
	Lid->SetupAttachment(LidPivot);
	Lid->SetRelativeLocation(FVector(45.f, 0.f, 12.f));
	Lid->SetRelativeScale3D(FVector(0.92f, 0.62f, 0.24f));
}

void ATreasureChest::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	MedievalAssets::Dress(Base, EMedievalShape::Cube, MedievalColors::Timber, true);
	MedievalAssets::Dress(Band, EMedievalShape::Cube, MedievalColors::Iron);
	MedievalAssets::Dress(Lid, EMedievalShape::Cube, MedievalColors::Door);
}

void ATreasureChest::BeginPlay()
{
	Super::BeginPlay();
	SetActorTickEnabled(false);
}

void ATreasureChest::Interact(AMedievalCharacter* By)
{
	if (bOpened || !By)
	{
		return;
	}
	bOpened = true;
	By->AddGold(GoldAmount);
	By->ShowMessage(FString::Printf(TEXT("You found %d gold."), GoldAmount));
	SetActorTickEnabled(true);
}

void ATreasureChest::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	LidAngle = FMath::FInterpTo(LidAngle, 105.f, DeltaSeconds, 5.f);
	LidPivot->SetRelativeRotation(FRotator(LidAngle, 0.f, 0.f));
	if (LidAngle > 104.f)
	{
		SetActorTickEnabled(false);
	}
}
