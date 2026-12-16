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

/**
 * A villager, elder or guard. Villagers wander around the square; everyone talks when spoken to.
 *
 * When the imported characters are in the project, this actor hides its blockout and rides along with an animated
 * character, which walks on the navigation mesh and looks at the player. Otherwise it moves the blockout itself.
 */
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

	/** Which MetaHuman from Tools/create_metahumans.sh this person is. */
	UPROPERTY(EditAnywhere, Category = "NPC")
	FString PersonName;

	/** Picks the sample character to use when the MetaHuman has not been made. */
	UPROPERTY(EditAnywhere, Category = "NPC")
	bool bIsWoman = false;

	/** Hair colour on the imported women. */
	UPROPERTY(EditAnywhere, Category = "NPC")
	FLinearColor HairColor = FLinearColor(0.10f, 0.05f, 0.025f);

	UPROPERTY(EditAnywhere, Category = "NPC")
	int32 RandomSeed = 1;

protected:
	virtual void BeginPlay() override;

private:
	void PickNewTarget();
	void SpawnAnimatedBody();
	void DressAnimatedBody();
	void TickAnimatedBody(float DeltaSeconds);
	void TickBlockBody(float DeltaSeconds);
	void StartWalking();
	void StopWalking();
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

	/** The animated character, when the imported assets are available. */
	UPROPERTY(Transient)
	TObjectPtr<AMedievalCharacter> AnimatedBody;

	bool bIsWalking = false;
	float HomeYaw = 0.f;

	FRandomStream Rng;
	FVector2D WanderTarget = FVector2D::ZeroVector;
	float WaitTime = 0.f;
	float TalkTime = 0.f;
	int32 LineIndex = 0;
	TWeakObjectPtr<AMedievalCharacter> TalkingTo;
};
