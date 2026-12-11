#include "MedievalSky.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"

namespace
{
	constexpr float SunLux = 10.f;
	constexpr float MoonLux = 0.25f;
	constexpr float SunYaw = -30.f;
}

AMedievalSky::AMedievalSky()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Root);

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(Root);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->Intensity = SunLux;
	Sun->bAtmosphereSunLight = true;
	Sun->AtmosphereSunLightIndex = 0;

	Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moon"));
	Moon->SetupAttachment(Root);
	Moon->SetMobility(EComponentMobility::Movable);
	Moon->Intensity = MoonLux;
	Moon->LightColor = FColor(160, 180, 255);
	Moon->bAtmosphereSunLight = true;
	Moon->AtmosphereSunLightIndex = 1;

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(Root);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;
	SkyLight->SourceType = ESkyLightSourceType::SLS_CapturedScene;

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(Root);

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(Root);
	Fog->SetFogDensity(0.01f);
	Fog->SetFogHeightFalloff(0.15f);
}

void AMedievalSky::BeginPlay()
{
	Super::BeginPlay();
	ApplyTimeOfDay();
}

void AMedievalSky::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float HoursPerSecond = 24.f / FMath::Max(DayLengthMinutes * 60.f, 1.f);
	TimeOfDay = FMath::Fmod(TimeOfDay + DeltaSeconds * HoursPerSecond * TimeScale, 24.f);
	ApplyTimeOfDay();
}

void AMedievalSky::ApplyTimeOfDay()
{
	// 06:00 sunrise, 12:00 noon, 18:00 sunset.
	const float Elevation = (TimeOfDay / 24.f) * 360.f - 90.f;
	Sun->SetWorldRotation(FRotator(-Elevation, SunYaw, 0.f));
	Moon->SetWorldRotation(FRotator(-(Elevation + 180.f), SunYaw, 0.f));

	const float SinElev = FMath::Sin(FMath::DegreesToRadians(Elevation));
	const float SunAmount = FMath::SmoothStep(-0.06f, 0.08f, SinElev);
	const float MoonAmount = FMath::SmoothStep(-0.06f, 0.08f, -SinElev);
	Sun->SetIntensity(SunLux * SunAmount);
	Moon->SetIntensity(MoonLux * MoonAmount);
	Sun->SetVisibility(SunAmount > 0.001f);
	Moon->SetVisibility(MoonAmount > 0.001f);
}
