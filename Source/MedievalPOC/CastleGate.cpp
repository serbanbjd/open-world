#include "CastleGate.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "MedievalAssets.h"
#include "MedievalCharacter.h"
#include "MedievalWorldLayout.h"

namespace
{
	constexpr int32 VerticalBars = 7;
	constexpr int32 HorizontalBars = 3;
	constexpr float GateLiftHeight = 520.f;
	constexpr float GateLiftSpeed = 160.f;
}

ACastleGate::ACastleGate()
{
	PrimaryActorTick.bCanEverTick = true;

	const float Width = MedievalWorld::CastleGateWidth;
	const float Height = MedievalWorld::CastleGateHeight;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Portcullis = CreateDefaultSubobject<USceneComponent>(TEXT("Portcullis"));
	Portcullis->SetupAttachment(Root);

	for (int32 i = 0; i < VerticalBars; ++i)
	{
		UStaticMeshComponent* Bar = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("VBar%d"), i));
		Bar->SetupAttachment(Portcullis);
		const float Y = -Width * 0.5f + 50.f + i * (Width - 100.f) / (VerticalBars - 1);
		Bar->SetRelativeLocation(FVector(0.f, Y, Height * 0.5f));
		Bar->SetRelativeScale3D(FVector(0.14f, 0.14f, Height / 100.f));
		Bars.Add(Bar);
	}
	for (int32 i = 0; i < HorizontalBars; ++i)
	{
		UStaticMeshComponent* Bar = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("HBar%d"), i));
		Bar->SetupAttachment(Portcullis);
		Bar->SetRelativeLocation(FVector(0.f, 0.f, 100.f + i * 175.f));
		Bar->SetRelativeScale3D(FVector(0.12f, Width / 100.f, 0.12f));
		Bars.Add(Bar);
	}

	// One invisible box does the blocking, so the gaps between bars don't matter.
	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Portcullis);
	Blocker->SetBoxExtent(FVector(25.f, Width * 0.5f, Height * 0.5f));
	Blocker->SetRelativeLocation(FVector(0.f, 0.f, Height * 0.5f));
	Blocker->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
}

void ACastleGate::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	for (UStaticMeshComponent* Bar : Bars)
	{
		MedievalAssets::Dress(Bar, EMedievalShape::Cube, MedievalColors::Iron);
	}
}

void ACastleGate::SetOpen(bool bInOpen)
{
	bOpen = bInOpen;
}

void ACastleGate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Target = bOpen ? GateLiftHeight : 0.f;
	if (!FMath::IsNearlyEqual(Lift, Target))
	{
		Lift = FMath::FInterpConstantTo(Lift, Target, DeltaSeconds, GateLiftSpeed);
		Portcullis->SetRelativeLocation(FVector(0.f, 0.f, Lift));
	}
}

AGateLever::AGateLever()
{
	PrimaryActorTick.bCanEverTick = true;
	InteractRadius = 260.f;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// The lever sits on the outside of the west wall, so it sticks out towards -X.
	Plate = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plate"));
	Plate->SetupAttachment(Root);
	Plate->SetRelativeScale3D(FVector(0.2f, 0.45f, 0.7f));

	Pivot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	Pivot->SetupAttachment(Root);
	Pivot->SetRelativeLocation(FVector(-12.f, 0.f, 0.f));

	Handle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Handle"));
	Handle->SetupAttachment(Pivot);
	Handle->SetRelativeLocation(FVector(-35.f, 0.f, 0.f));
	Handle->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
	Handle->SetRelativeScale3D(FVector(0.07f, 0.07f, 0.7f));

	Knob = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Knob"));
	Knob->SetupAttachment(Pivot);
	Knob->SetRelativeLocation(FVector(-72.f, 0.f, 0.f));
	Knob->SetRelativeScale3D(FVector(0.16f));
}

void AGateLever::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	MedievalAssets::Dress(Plate, EMedievalShape::Cube, MedievalColors::Timber, true);
	MedievalAssets::Dress(Handle, EMedievalShape::Cylinder, MedievalColors::Iron);
	MedievalAssets::Dress(Knob, EMedievalShape::Sphere, MedievalColors::Banner);
}

FString AGateLever::GetPrompt(const AMedievalCharacter* By) const
{
	return (Gate && Gate->IsOpen()) ? TEXT("Pull lever (close the gate)") : TEXT("Pull lever (open the gate)");
}

void AGateLever::Interact(AMedievalCharacter* By)
{
	if (!Gate)
	{
		return;
	}
	Gate->SetOpen(!Gate->IsOpen());
	if (By)
	{
		By->ShowMessage(Gate->IsOpen() ? TEXT("Chains rattle as the portcullis rises.") : TEXT("The portcullis slams shut."));
	}
}

void AGateLever::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Target = (Gate && Gate->IsOpen()) ? 35.f : -35.f;
	HandleAngle = FMath::FInterpTo(HandleAngle, Target, DeltaSeconds, 8.f);
	Pivot->SetRelativeRotation(FRotator(HandleAngle, 0.f, 0.f));
}
