#include "MedievalHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "MedievalCharacter.h"
#include "MedievalInteractable.h"
#include "MedievalNPC.h"
#include "MedievalSky.h"
#include "MedievalWorldLayout.h"
#include "RelicPickup.h"

namespace
{
	/** +X is north and +Y is east. */
	FString CompassName(const FVector& Dir)
	{
		static const TCHAR* Names[] = { TEXT("N"), TEXT("NE"), TEXT("E"), TEXT("SE"), TEXT("S"), TEXT("SW"), TEXT("W"), TEXT("NW") };
		const float Heading = FMath::RadiansToDegrees(FMath::Atan2((float)Dir.Y, (float)Dir.X));
		const int32 Index = ((FMath::RoundToInt(Heading / 45.f) % 8) + 8) % 8;
		return Names[Index];
	}
}

void AMedievalHUD::DrawHUD()
{
	Super::DrawHUD();

	AMedievalCharacter* Player = Cast<AMedievalCharacter>(GetOwningPawn());
	if (!Canvas || !Player || !GEngine)
	{
		return;
	}

	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();
	UFont* Large = GEngine->GetLargeFont();
	const float SX = Canvas->ClipX;
	const float SY = Canvas->ClipY;
	const float UI = FMath::Max(1.f, SY / 1080.f);
	const FLinearColor Panel(0.f, 0.f, 0.f, 0.45f);
	const FLinearColor White(1.f, 1.f, 1.f, 1.f);
	const FLinearColor GoldText(1.f, 0.82f, 0.3f, 1.f);

	// Time of day and facing.
	FString TimeText = TEXT("");
	TActorIterator<AMedievalSky> SkyIterator(GetWorld());
	if (SkyIterator)
	{
		const float T = SkyIterator->GetTimeOfDay();
		TimeText = FString::Printf(TEXT("%02d:%02d"), FMath::FloorToInt32(T), FMath::FloorToInt32(FMath::Frac(T) * 60.f));
	}
	const FString Facing = CompassName(Player->GetControlRotation().Vector());

	// Objective.
	FString Objective;
	bool bHasTarget = false;
	FVector Target = FVector::ZeroVector;
	auto FindElder = [&]()
	{
		for (TActorIterator<AMedievalNPC> It(GetWorld()); It; ++It)
		{
			if (It->NPCRole == ENPCRole::Elder)
			{
				Target = It->GetActorLocation();
				bHasTarget = true;
				return;
			}
		}
	};

	switch (Player->GetQuestStage())
	{
	case EQuestStage::NotStarted:
		Objective = TEXT("Speak with Elder Maren by the village well");
		FindElder();
		break;
	case EQuestStage::FindRelic:
		Objective = TEXT("Recover the Sunstone from the hilltop castle");
		if (TActorIterator<ARelicPickup> RelicIterator(GetWorld()); RelicIterator)
		{
			Target = RelicIterator->GetActorLocation();
			bHasTarget = true;
		}
		if (!bHasTarget)
		{
			Target = FVector(MedievalWorld::CastleCenter(), MedievalWorld::CastleHeight());
			bHasTarget = true;
		}
		break;
	case EQuestStage::ReturnRelic:
		Objective = TEXT("Return the Sunstone to Elder Maren");
		FindElder();
		break;
	case EQuestStage::Complete:
		Objective = TEXT("Quest complete. The valley is yours to explore.");
		break;
	}
	if (bHasTarget)
	{
		const FVector To = Target - Player->GetActorLocation();
		Objective += FString::Printf(TEXT("  (%d m %s)"), FMath::RoundToInt32(To.Size2D() / 100.f), *CompassName(To));
	}

	// Top-left panel.
	float ObjW = 0.f, ObjH = 0.f;
	GetTextSize(Objective, ObjW, ObjH, Medium, UI);
	DrawRect(Panel, 20.f * UI, 20.f * UI, FMath::Max(420.f * UI, ObjW + 40.f * UI), 118.f * UI);
	DrawText(FString::Printf(TEXT("Gold: %d"), Player->GetGold()), GoldText, 36.f * UI, 28.f * UI, Large, UI);
	DrawText(FString::Printf(TEXT("%s    Facing %s"), *TimeText, *Facing), White, 36.f * UI, 62.f * UI, Medium, UI);
	DrawText(Objective, White, 36.f * UI, 92.f * UI, Medium, UI);

	// Interact prompt.
	if (AMedievalInteractable* Focus = Player->GetFocusedInteractable())
	{
		const FString Prompt = FString::Printf(TEXT("[E]  %s"), *Focus->GetPrompt(Player));
		float W = 0.f, H = 0.f;
		GetTextSize(Prompt, W, H, Large, UI * 1.1f);
		const float X = (SX - W) * 0.5f;
		const float Y = SY * 0.72f;
		DrawRect(Panel, X - 16.f * UI, Y - 8.f * UI, W + 32.f * UI, H + 16.f * UI);
		DrawText(Prompt, White, X, Y, Large, UI * 1.1f);
	}

	// Message log, newest at the bottom.
	const TArray<FHudMessage>& Messages = Player->GetMessages();
	float Y = SY - 70.f * UI;
	for (int32 i = Messages.Num() - 1; i >= 0; --i)
	{
		const FHudMessage& Msg = Messages[i];
		float W = 0.f, H = 0.f;
		GetTextSize(Msg.Text, W, H, Medium, UI);
		Y -= H + 8.f * UI;
		const float Alpha = FMath::Clamp(Msg.TimeLeft, 0.f, 1.f);
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.45f * Alpha), 20.f * UI, Y - 4.f * UI, W + 24.f * UI, H + 8.f * UI);
		DrawText(Msg.Text, FLinearColor(1.f, 1.f, 1.f, Alpha), 32.f * UI, Y, Medium, UI);
	}

	DrawText(TEXT("WASD move   Mouse look   Space jump   Shift sprint   E interact   Hold T: fast-forward time"),
		FLinearColor(1.f, 1.f, 1.f, 0.6f), 20.f * UI, SY - 32.f * UI, Small, UI);
}
