#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MedievalGameMode.generated.h"

class AMedievalWorldGenerator;

/**
 * Builds the whole world when the game starts, so any empty level can host it.
 * Set as the project's default game mode in Config/DefaultEngine.ini.
 */
UCLASS()
class MEDIEVALPOC_API AMedievalGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMedievalGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

private:
	void EnsureWorldBuilt();

	UPROPERTY(Transient)
	TObjectPtr<AMedievalWorldGenerator> Generator;
};
