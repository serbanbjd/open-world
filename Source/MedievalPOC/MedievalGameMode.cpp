#include "MedievalGameMode.h"

#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Containers/Ticker.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "HAL/PlatformTime.h"
#include "GameFramework/PlayerStart.h"
#include "MedievalCharacter.h"
#include "MedievalHUD.h"
#include "MedievalSky.h"
#include "MedievalWorldGenerator.h"

AMedievalGameMode::AMedievalGameMode()
{
	DefaultPawnClass = AMedievalCharacter::StaticClass();
	HUDClass = AMedievalHUD::StaticClass();
}

void AMedievalGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	EnsureWorldBuilt();
}

void AMedievalGameMode::EnsureWorldBuilt()
{
	UWorld* World = GetWorld();
	if (!World || Generator)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	TActorIterator<AMedievalWorldGenerator> ExistingGeneratorIterator(World);
	if (ExistingGeneratorIterator)
	{
		Generator = *ExistingGeneratorIterator;
	}
	if (!Generator)
	{
		Generator = World->SpawnActor<AMedievalWorldGenerator>(AMedievalWorldGenerator::StaticClass(), FTransform::Identity, Params);
	}
	if (Generator)
	{
		Generator->Generate();
	}

	const bool bHasSky = static_cast<bool>(TActorIterator<AMedievalSky>(World));
	if (!bHasSky)
	{
		World->SpawnActor<AMedievalSky>(AMedievalSky::StaticClass(), FTransform::Identity, Params);
	}
}

AActor* AMedievalGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	EnsureWorldBuilt();
	if (Generator && Generator->GetPlayerStart())
	{
		return Generator->GetPlayerStart();
	}
	return Super::ChoosePlayerStart_Implementation(Player);
}

void AMedievalGameMode::BeginPlay()
{
	Super::BeginPlay();
	ApplyCommandLineOptions();
}

void AMedievalGameMode::ApplyCommandLineOptions()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	float StartHour = 0.f;
	if (FParse::Value(FCommandLine::Get(), TEXT("TimeOfDay="), StartHour))
	{
		for (TActorIterator<AMedievalSky> SkyIterator(World); SkyIterator; ++SkyIterator)
		{
			SkyIterator->TimeOfDay = FMath::Fmod(FMath::Max(StartHour, 0.f), 24.f);
		}
	}

	float ScreenshotDelaySeconds = 0.f;
	if (FParse::Value(FCommandLine::Get(), TEXT("AutoScreenshot="), ScreenshotDelaySeconds))
	{
		// Hold the clock and the camera still so the picture shows what was asked for.
		for (TActorIterator<AMedievalSky> SkyIterator(World); SkyIterator; ++SkyIterator)
		{
			SkyIterator->SetTimeScale(0.f);
		}
		FRotator ViewRotation(-8.f, 45.f, 0.f);
		FParse::Value(FCommandLine::Get(), TEXT("ViewYaw="), ViewRotation.Yaw);
		FParse::Value(FCommandLine::Get(), TEXT("ViewPitch="), ViewRotation.Pitch);

		// Real time, not game time, so a slow first minute (shaders compiling) still ends in a picture.
		const double StartRealSeconds = FPlatformTime::Seconds();
		const double ShotAtSeconds = StartRealSeconds + FMath::Max(ScreenshotDelaySeconds, 1.f);
		TWeakObjectPtr<UWorld> WeakWorld = World;
		bool bScreenshotRequested = false;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
			[WeakWorld, ShotAtSeconds, ViewRotation, bScreenshotRequested](float) mutable
			{
				const double NowSeconds = FPlatformTime::Seconds();
				if (UWorld* TickWorld = WeakWorld.Get())
				{
					if (APlayerController* PlayerController = TickWorld->GetFirstPlayerController())
					{
						PlayerController->SetControlRotation(ViewRotation);
					}
				}
				
				if (!bScreenshotRequested && NowSeconds >= ShotAtSeconds && WeakWorld.IsValid())
				{
					const FString ScreenshotPath = FPaths::ScreenShotDir() / FString::Printf(TEXT("MedievalPOC_%s.png"), *FDateTime::Now().ToString());
					FScreenshotRequest::RequestScreenshot(ScreenshotPath, /*bShowUI=*/false, /*bAddFilenameSuffix=*/false);
					UE_LOG(LogTemp, Display, TEXT("AutoScreenshot: saving %s"), *ScreenshotPath);
					bScreenshotRequested = true;
					return true;
				}
				if (bScreenshotRequested && NowSeconds >= ShotAtSeconds + 4.0)
				{
					FPlatformMisc::RequestExit(false, TEXT("AutoScreenshot"));
					return false;
				}
				return true;
			}), 0.f);
	}
}
