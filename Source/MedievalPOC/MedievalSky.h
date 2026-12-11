#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MedievalSky.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;

/** Sun, moon, sky, ambient light and fog, with a day/night cycle. */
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

	float TimeScale = 1.f;
};
