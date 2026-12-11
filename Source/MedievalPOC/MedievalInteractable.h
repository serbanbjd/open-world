#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MedievalInteractable.generated.h"

class AMedievalCharacter;

/** Anything the player can use with the interact key. The character picks the nearest one in front of the camera. */
UCLASS(Abstract)
class MEDIEVALPOC_API AMedievalInteractable : public AActor
{
	GENERATED_BODY()

public:
	AMedievalInteractable();

	virtual FString GetPrompt(const AMedievalCharacter* By) const { return TEXT("Use"); }
	virtual bool CanInteract(const AMedievalCharacter* By) const { return true; }
	virtual void Interact(AMedievalCharacter* By) {}
	virtual FVector GetInteractLocation() const { return GetActorLocation(); }

	/** How close the player must be, in cm. */
	UPROPERTY(EditAnywhere, Category = "Interaction")
	float InteractRadius = 280.f;
};
