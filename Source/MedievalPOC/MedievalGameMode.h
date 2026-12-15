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
	virtual void BeginPlay() override;

private:
	/**
	 * For checking the look without clicking around. Command-line options:
	 *   -TimeOfDay=18.5          start at that hour
	 *   -AutoScreenshot=40       hold the clock and camera, take a screenshot (Saved/Screenshots) after that many seconds, then quit
	 *   -ViewYaw=45 -ViewPitch=-8   camera direction for the screenshot
	 */
	void ApplyCommandLineOptions();

	void EnsureWorldBuilt();

	UPROPERTY(Transient)
	TObjectPtr<AMedievalWorldGenerator> Generator;
};
