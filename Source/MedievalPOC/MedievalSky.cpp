#include "MedievalSky.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Materials/MaterialInterface.h"

namespace
{
	constexpr float SunLux = 10.f;
	constexpr float MoonLux = 0.25f;
	constexpr float SunYaw = -30.f;

	/** Exposure compensation in stops. The day value is the engine's default. */
	constexpr float DayExposureBias = 1.f;
	constexpr float NightExposureBias = -1.2f;

	/** The engine's ready-made volumetric cloud material. */
	const TCHAR* CloudMaterialPath = TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst");

	void ConfigureCameraLook(FPostProcessSettings& Settings)
	{
		// Exposure: let the eye adapt between bright noon and dark interiors/night, but not wildly.
		Settings.bOverride_AutoExposureMethod = true;
		Settings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
		Settings.bOverride_AutoExposureMinBrightness = true;
		Settings.AutoExposureMinBrightness = -10.f; // engine default; a higher floor leaves dusk and night almost black
		Settings.bOverride_AutoExposureMaxBrightness = true;
		Settings.AutoExposureMaxBrightness = 10.f;
		Settings.bOverride_AutoExposureSpeedUp = true;
		Settings.AutoExposureSpeedUp = 2.f;
		Settings.bOverride_AutoExposureSpeedDown = true;
		Settings.AutoExposureSpeedDown = 1.f;

		// Local exposure keeps detail in bright sky and in shadow at the same time.
		Settings.bOverride_LocalExposureHighlightContrastScale = true;
		Settings.LocalExposureHighlightContrastScale = 0.8f;
		Settings.bOverride_LocalExposureShadowContrastScale = true;
		Settings.LocalExposureShadowContrastScale = 0.8f;

		// Soft glow around the sun and bright surfaces, a touch of lens character.
		Settings.bOverride_BloomIntensity = true;
		Settings.BloomIntensity = 0.45f;
		Settings.bOverride_LensFlareIntensity = true;
		Settings.LensFlareIntensity = 0.15f;
		Settings.bOverride_VignetteIntensity = true;
		Settings.VignetteIntensity = 0.3f;
		Settings.bOverride_SceneFringeIntensity = true;
		Settings.SceneFringeIntensity = 0.f;
		Settings.bOverride_MotionBlurAmount = true;
		Settings.MotionBlurAmount = 0.25f;

		// A warm, slightly rich grade: the classic fantasy-game look.
		Settings.bOverride_WhiteTemp = true;
		Settings.WhiteTemp = 6200.f;
		Settings.bOverride_ColorSaturation = true;
		Settings.ColorSaturation = FVector4(1.08f, 1.06f, 1.f, 1.f);
		Settings.bOverride_ColorContrast = true;
		Settings.ColorContrast = FVector4(1.06f, 1.06f, 1.06f, 1.f);
		Settings.bOverride_ColorGammaShadows = true;
		Settings.ColorGammaShadows = FVector4(0.98f, 0.99f, 1.03f, 1.f);
		Settings.bOverride_ColorGainHighlights = true;
		Settings.ColorGainHighlights = FVector4(1.03f, 1.01f, 0.97f, 1.f);

		// Contact shadows in crevices; Lumen does the large-scale bounce light.
		Settings.bOverride_AmbientOcclusionIntensity = true;
		Settings.AmbientOcclusionIntensity = 0.6f;
		Settings.bOverride_AmbientOcclusionRadius = true;
		Settings.AmbientOcclusionRadius = 120.f;

		// Higher-quality Lumen bounce light and reflections.
		Settings.bOverride_DynamicGlobalIlluminationMethod = true;
		Settings.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::Lumen;
		Settings.bOverride_ReflectionMethod = true;
		Settings.ReflectionMethod = EReflectionMethod::Lumen;
		Settings.bOverride_LumenSceneLightingQuality = true;
		Settings.LumenSceneLightingQuality = 1.5f;
		Settings.bOverride_LumenFinalGatherQuality = true;
		Settings.LumenFinalGatherQuality = 1.5f;
		Settings.bOverride_LumenSkylightLeaking = true;
		Settings.LumenSkylightLeaking = 0.1f;
	}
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
	Sun->LightSourceAngle = 0.6f;          // slightly soft shadow edges
	Sun->bCastCloudShadows = true;         // cloud shadows sweep across the land
	Sun->CloudShadowStrength = 0.6f;
	Sun->bCastShadowsOnClouds = true;
	Sun->bEnableLightShaftBloom = true;    // god rays through trees and towers
	Sun->BloomScale = 0.15f;
	Sun->BloomThreshold = 4.f;
	Sun->bEnableLightShaftOcclusion = true;
	Sun->VolumetricScatteringIntensity = 1.5f;

	Moon = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moon"));
	Moon->SetupAttachment(Root);
	Moon->SetMobility(EComponentMobility::Movable);
	Moon->Intensity = MoonLux;
	Moon->LightColor = FColor(160, 180, 255);
	Moon->bAtmosphereSunLight = true;
	Moon->AtmosphereSunLightIndex = 1;
	Moon->CastShadows = true;
	Moon->bCastCloudShadows = true;

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(Root);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;
	SkyLight->SourceType = ESkyLightSourceType::SLS_CapturedScene;
	SkyLight->bLowerHemisphereIsBlack = false;
	SkyLight->LowerHemisphereColor = FLinearColor(0.035f, 0.03f, 0.02f);
	SkyLight->bCloudAmbientOcclusion = true;
	SkyLight->CloudAmbientOcclusionStrength = 0.6f;

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(Root);
	// The world is only a few km across, so stretch the aerial perspective to get
	// visible depth haze: far hills fade to blue, which sells the scale.
	Atmosphere->AerialPespectiveViewDistanceScale = 10.f;
	Atmosphere->MieScatteringScale = 0.006f; // a little more haze around the sun
	Atmosphere->HeightFogContribution = 0.6f;

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(Root);
	Fog->SetFogDensity(0.02f);
	Fog->SetFogHeightFalloff(0.08f);
	Fog->SetStartDistance(1500.f);
	Fog->SetFogMaxOpacity(0.9f);
	Fog->SetDirectionalInscatteringExponent(8.f);
	Fog->SetDirectionalInscatteringColor(FLinearColor(0.35f, 0.25f, 0.15f));
	// Ground mist that pools in the valleys.
	Fog->SecondFogData.FogDensity = 0.04f;
	Fog->SecondFogData.FogHeightFalloff = 0.6f;
	Fog->SecondFogData.FogHeightOffset = 0.f;
	// Volumetric fog lets the sun cast visible shafts through the air.
	Fog->SetVolumetricFog(true);
	Fog->VolumetricFogScatteringDistribution = 0.6f;
	Fog->VolumetricFogExtinctionScale = 0.6f;
	Fog->VolumetricFogDistance = 12000.f;

	Clouds = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("Clouds"));
	Clouds->SetupAttachment(Root);
	Clouds->LayerBottomAltitude = 2.f; // km
	Clouds->LayerHeight = 6.f;         // km

	PostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("PostProcess"));
	PostProcess->SetupAttachment(Root);
	PostProcess->bUnbound = true;
	PostProcess->Priority = -1.f; // anything placed later by hand wins
	ConfigureCameraLook(PostProcess->Settings);
}

void AMedievalSky::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* CloudMaterial = LoadObject<UMaterialInterface>(nullptr, CloudMaterialPath))
	{
		Clouds->SetMaterial(CloudMaterial);
	}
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

	// Auto exposure would brighten moonlight until it looks like day, so hold the picture darker once dusk is over.
	const float NightAmount = FMath::SmoothStep(0.08f, 0.4f, -SinElev);
	PostProcess->Settings.bOverride_AutoExposureBias = true;
	PostProcess->Settings.AutoExposureBias = FMath::Lerp(DayExposureBias, NightExposureBias, NightAmount);

	// Long golden-hour shadows read better with a warmer, softer sun.
	const float GoldenHour = 1.f - FMath::SmoothStep(0.05f, 0.45f, FMath::Abs(SinElev));
	Sun->SetUseTemperature(true);
	Sun->SetTemperature(FMath::Lerp(6000.f, 4300.f, GoldenHour));
}
