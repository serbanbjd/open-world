#include "RelicPickup.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "MedievalAssets.h"
#include "MedievalCharacter.h"

ARelicPickup::ARelicPickup()
{
	PrimaryActorTick.bCanEverTick = true;
	InteractRadius = 250.f;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Gem = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Gem"));
	Gem->SetupAttachment(Root);
	Gem->SetRelativeScale3D(FVector(0.35f, 0.35f, 0.5f));

	Ring = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ring"));
	Ring->SetupAttachment(Gem);
	Ring->SetRelativeScale3D(FVector(1.6f, 1.6f, 0.08f));

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Root);
	Glow->IntensityUnits = ELightUnits::Candelas;
	Glow->Intensity = 40.f;
	Glow->LightColor = FColor(255, 190, 90);
	Glow->AttenuationRadius = 900.f;
	Glow->SetMobility(EComponentMobility::Movable);
}

void ARelicPickup::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	MedievalAssets::Dress(Gem, EMedievalShape::Sphere, MedievalColors::Gold);
	MedievalAssets::Dress(Ring, EMedievalShape::Cylinder, MedievalColors::Iron);
}

void ARelicPickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	Gem->SetRelativeLocation(FVector(0.f, 0.f, FMath::Sin(Time * 2.f) * 10.f));
	Gem->SetRelativeRotation(FRotator(0.f, Time * 45.f, 0.f));
	Glow->SetIntensity(40.f + FMath::Sin(Time * 3.f) * 8.f);
}

void ARelicPickup::Interact(AMedievalCharacter* By)
{
	if (!By)
	{
		return;
	}
	if (By->GetQuestStage() != EQuestStage::Complete)
	{
		By->SetQuestStage(EQuestStage::ReturnRelic);
	}
	By->ShowMessage(TEXT("You take the Sunstone. It is warm to the touch. Return it to Elder Maren."), 8.f);
	Destroy();
}
