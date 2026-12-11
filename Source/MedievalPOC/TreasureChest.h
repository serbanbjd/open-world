#pragma once

#include "CoreMinimal.h"
#include "MedievalInteractable.h"
#include "TreasureChest.generated.h"

class UStaticMeshComponent;

/** A chest that opens once and gives gold. */
UCLASS()
class MEDIEVALPOC_API ATreasureChest : public AMedievalInteractable
{
	GENERATED_BODY()

public:
	ATreasureChest();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	virtual FString GetPrompt(const AMedievalCharacter* By) const override { return TEXT("Open chest"); }
	virtual bool CanInteract(const AMedievalCharacter* By) const override { return !bOpened; }
	virtual void Interact(AMedievalCharacter* By) override;
	virtual FVector GetInteractLocation() const override { return GetActorLocation() + FVector(0.f, 0.f, 40.f); }

	UPROPERTY(EditAnywhere, Category = "Chest")
	int32 GoldAmount = 25;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Base;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Band;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> LidPivot;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Lid;

	bool bOpened = false;
	float LidAngle = 0.f;
};
