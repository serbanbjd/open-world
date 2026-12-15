#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MedievalSky.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class UVolumetricCloudComponent;
class UPostProcessComponent;

/** Sun, moon, sky, volumetric clouds, ambient light, fog and the camera look (post-process), with a day/night cycle. */
UCLASS()
class MEDIEVALPOC_API AMedievalSky : public AActor
{
	GENERATED_BODY()

public:
	AMedievalSky();

	virtual void Tick(float DeltaSeconds) override;

	/** Hours, 0-24. */
	float GetTimeOfDay() const { return TimeOfDay; }
	void SetTimeScale(float Scale) { TimeScale = Scale; }

	UPROPERTY(EditAnywhere, Category = "Time")
	float TimeOfDay = 9.5f;

	/** Real minutes for one full day. */
	UPROPERTY(EditAnywhere, Category = "Time")
	float DayLengthMinutes = 12.f;

protected:
	virtual void BeginPlay() override;

private:
	void ApplyTimeOfDay();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UDirectionalLightComponent> Sun;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UDirectionalLightComponent> Moon;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkyLightComponent> SkyLight;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkyAtmosphereComponent> Atmosphere;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UExponentialHeightFogComponent> Fog;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UVolumetricCloudComponent> Clouds;

	/** Unbound, so it sets the look for every camera in the world. */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPostProcessComponent> PostProcess;

	float TimeScale = 1.f;
};
