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
	 *   -ScreenshotCount=6       take this many, half a second apart, to check movement
	 *   -PressKeys=W+LeftShift+SpaceBar   press and hold these keys one second apart, from two seconds before the first picture
	 *   -VisitPerson=Maren       go and talk to the person with this name two seconds before the first picture.
	 *                            ViewYaw is then measured from behind the player
	 */
	void ApplyCommandLineOptions();

	/**
	 * Measures frame times without a frame limit, writes a summary to a file and quits. Works in release builds too, which have no log.
	 *   -MeasureTo=/path/result.txt -MeasureAfter=60 -MeasureSeconds=20   works with -TimeOfDay and the view options above
	 */
	void StartMeasuring();

	void EnsureWorldBuilt();

	UPROPERTY(Transient)
	TObjectPtr<AMedievalWorldGenerator> Generator;
};
