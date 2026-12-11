#pragma once

#include "CoreMinimal.h"
#include "MedievalInteractable.h"
#include "MedievalNPC.generated.h"

class UCapsuleComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class ENPCRole : uint8
{
	Villager,
	Elder,
	Guard
};

/** A simple villager, elder or guard. Villagers wander around the square; everyone talks when spoken to. */
UCLASS()
class MEDIEVALPOC_API AMedievalNPC : public AMedievalInteractable
{
	GENERATED_BODY()

public:
	AMedievalNPC();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	virtual FString GetPrompt(const AMedievalCharacter* By) const override;
	virtual void Interact(AMedievalCharacter* By) override;

	UPROPERTY(EditAnywhere, Category = "NPC")
	ENPCRole NPCRole = ENPCRole::Villager;

	UPROPERTY(EditAnywhere, Category = "NPC")
	FString DisplayName = TEXT("Villager");

	UPROPERTY(EditAnywhere, Category = "NPC")
	TArray<FString> Lines;

	UPROPERTY(EditAnywhere, Category = "NPC")
	bool bWanders = false;

	UPROPERTY(EditAnywhere, Category = "NPC")
	float WanderRadius = 2000.f;

	UPROPERTY(EditAnywhere, Category = "NPC")
	FVector WanderCenter = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "NPC")
	FLinearColor ClothesColor = FLinearColor(0.3f, 0.18f, 0.09f);

	UPROPERTY(EditAnywhere, Category = "NPC")
	FLinearColor HatColor = FLinearColor(0.38f, 0.29f, 0.12f);

	UPROPERTY(EditAnywhere, Category = "NPC")
	int32 RandomSeed = 1;

protected:
	virtual void BeginPlay() override;

private:
	void PickNewTarget();
	void SayLine(AMedievalCharacter* By, const FString& Line);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCapsuleComponent> Capsule;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Hat;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Prop;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> PropTip;

	FRandomStream Rng;
	FVector2D WanderTarget = FVector2D::ZeroVector;
	float WaitTime = 0.f;
	float TalkTime = 0.f;
	int32 LineIndex = 0;
	TWeakObjectPtr<AMedievalCharacter> TalkingTo;
};
