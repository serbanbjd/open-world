#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MedievalInteractable.h"
#include "CastleGate.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/** The castle portcullis. Spans the gate opening along its local Y axis and slides up when opened. */
UCLASS()
class MEDIEVALPOC_API ACastleGate : public AActor
{
	GENERATED_BODY()

public:
	ACastleGate();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	void SetOpen(bool bInOpen);
	bool IsOpen() const { return bOpen; }

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Portcullis;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> Blocker;

	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<UStaticMeshComponent>> Bars;

	bool bOpen = false;
	float Lift = 0.f;
};

/** A lever on the castle wall that opens and closes the gate. */
UCLASS()
class MEDIEVALPOC_API AGateLever : public AMedievalInteractable
{
	GENERATED_BODY()

public:
	AGateLever();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	virtual FString GetPrompt(const AMedievalCharacter* By) const override;
	virtual void Interact(AMedievalCharacter* By) override;

	UPROPERTY(EditAnywhere, Category = "Lever")
	TObjectPtr<ACastleGate> Gate;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Plate;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Pivot;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Handle;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Knob;

	float HandleAngle = -35.f;
};
