#pragma once

#include "CoreMinimal.h"
#include "MedievalInteractable.h"
#include "RelicPickup.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/** The quest item: a glowing stone that floats above its pedestal in the castle courtyard. */
UCLASS()
class MEDIEVALPOC_API ARelicPickup : public AMedievalInteractable
{
	GENERATED_BODY()

public:
	ARelicPickup();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	virtual FString GetPrompt(const AMedievalCharacter* By) const override { return TEXT("Take the Sunstone"); }
	virtual void Interact(AMedievalCharacter* By) override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Gem;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Ring;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> Glow;

	float Time = 0.f;
};
