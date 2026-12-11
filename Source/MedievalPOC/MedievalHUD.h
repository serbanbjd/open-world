#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MedievalHUD.generated.h"

/** Canvas HUD: gold, time of day, quest objective with distance and direction, interact prompt and messages. */
UCLASS()
class MEDIEVALPOC_API AMedievalHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
