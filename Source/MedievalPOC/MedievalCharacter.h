#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MedievalCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
class UStaticMeshComponent;
class AMedievalInteractable;
struct FInputActionValue;

UENUM(BlueprintType)
enum class EQuestStage : uint8
{
	NotStarted,
	FindRelic,
	ReturnRelic,
	Complete
};

USTRUCT()
struct FHudMessage
{
	GENERATED_BODY()

	UPROPERTY()
	FString Text;

	UPROPERTY()
	float TimeLeft = 0.f;
};

/**
 * Third-person adventurer. Input is built in C++ with Enhanced Input, so the project needs no input assets.
 *
 * Two bodies: without any downloaded assets it is a blockout made from basic shapes. After Tools/import_characters.sh,
 * the Game Animation Sample's character Blueprint is a child of this class and brings a skeletal mesh, motion matching
 * and its own movement input (see LoadAnimatedClass).
 */
UCLASS()
class MEDIEVALPOC_API AMedievalCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMedievalCharacter();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void PawnClientRestart() override;
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;

	/** The imported, animated child Blueprint, or null when the sample's assets are not in the project. */
	static TSubclassOf<AMedievalCharacter> LoadAnimatedClass();

	/** True when this is the imported character with a skeletal mesh rather than the blockout. */
	bool IsAnimated() const;

	/** Replace the visible body with one of the sample's retargeted characters, such as BP_Echo. Animated characters only. */
	bool SetAppearance(const TCHAR* AppearanceClassPath);

	/** Replace the visible body with a MetaHuman from Tools/create_metahumans.sh. Returns false when it has not been made. */
	bool SetMetaHumanAppearance(const FString& PersonName, const FLinearColor& TunicColor);

	/** The actor that shows the current appearance, if any. */
	AActor* GetAppearanceActor() const;

	/** Set a flag in the sample's input state, such as "WantsToWalk" or "WantsToStrafe". Animated characters only. */
	void SetAnimationInputFlag(const FString& FlagName, bool bValue);

	void ShowMessage(const FString& Text, float Duration = 6.f);
	void AddGold(int32 Amount);
	int32 GetGold() const { return Gold; }

	EQuestStage GetQuestStage() const { return QuestStage; }
	void SetQuestStage(EQuestStage NewStage);

	const TArray<FHudMessage>& GetMessages() const { return Messages; }
	AMedievalInteractable* GetFocusedInteractable() const { return FocusedInteractable.Get(); }

	UPROPERTY(EditAnywhere, Category = "Movement")
	float WalkSpeed = 450.f;

	UPROPERTY(EditAnywhere, Category = "Movement")
	float SprintSpeed = 950.f;

protected:
	virtual void BeginPlay() override;

private:
	void BuildInputAssets();
	void AddMappingContext();
	void UpdateFocus();

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartSprint();
	void StopSprint();
	void Interact();
	void StartTimeSkip();
	void StopTimeSkip();
	void SetSkyTimeScale(float Scale);

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> Torso;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> Helmet;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> Visor;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> Cape;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> Shield;

	UPROPERTY(VisibleAnywhere, Category = "Body")
	TObjectPtr<UStaticMeshComponent> Sword;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> TimeSkipAction;

	int32 Gold = 0;
	EQuestStage QuestStage = EQuestStage::NotStarted;
	TArray<FHudMessage> Messages;
	TWeakObjectPtr<AMedievalInteractable> FocusedInteractable;
	FVector SpawnLocation = FVector::ZeroVector;
};
