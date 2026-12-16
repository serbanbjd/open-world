#include "MedievalGameMode.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "DynamicRHI.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "RenderCore.h"
#include "RenderTimer.h"
#include "Scalability.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Containers/Ticker.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "HAL/PlatformTime.h"
#include "GameFramework/PlayerStart.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "MedievalCharacter.h"
#include "MedievalHUD.h"
#include "MedievalNPC.h"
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
	if (TSubclassOf<AMedievalCharacter> AnimatedClass = AMedievalCharacter::LoadAnimatedClass())
	{
		DefaultPawnClass = AnimatedClass;
	}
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
	StartMeasuring();
}

void AMedievalGameMode::StartMeasuring()
{
	FString ResultPath;
	UWorld* World = GetWorld();
	if (!World || !FParse::Value(FCommandLine::Get(), TEXT("MeasureTo="), ResultPath))
	{
		return;
	}
	float SecondsBefore = 60.f;
	float SecondsToMeasure = 20.f;
	FRotator ViewRotation(-8.f, 45.f, 0.f);
	FParse::Value(FCommandLine::Get(), TEXT("MeasureAfter="), SecondsBefore);
	FParse::Value(FCommandLine::Get(), TEXT("MeasureSeconds="), SecondsToMeasure);
	FParse::Value(FCommandLine::Get(), TEXT("ViewYaw="), ViewRotation.Yaw);
	FParse::Value(FCommandLine::Get(), TEXT("ViewPitch="), ViewRotation.Pitch);
	for (TActorIterator<AMedievalSky> SkyIterator(World); SkyIterator; ++SkyIterator)
	{
		SkyIterator->SetTimeScale(0.f);
	}

	auto SetConsoleVariable = [](const TCHAR* Name, int32 Value)
	{
		if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			Variable->Set(Value, ECVF_SetByConsole);
		}
	};
	SetConsoleVariable(TEXT("r.VSync"), 0);
	SetConsoleVariable(TEXT("r.VSyncEditor"), 0);
	SetConsoleVariable(TEXT("t.MaxFPS"), 0);

	const double MeasureFromSeconds = FPlatformTime::Seconds() + SecondsBefore;
	const double MeasureUntilSeconds = MeasureFromSeconds + SecondsToMeasure;
	TWeakObjectPtr<UWorld> WeakWorld = World;
	double PreviousSeconds = 0.0;
	double GameThreadTotal = 0.0;
	double RenderThreadTotal = 0.0;
	double GpuTotal = 0.0;
	TArray<double> FrameMilliseconds;
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
		[=](float) mutable
		{
			const double NowSeconds = FPlatformTime::Seconds();
			APlayerController* PlayerController = WeakWorld.IsValid() ? WeakWorld->GetFirstPlayerController() : nullptr;
			if (PlayerController)
			{
				if (!PlayerController->IsLookInputIgnored())
				{
					PlayerController->SetIgnoreLookInput(true);
				}
				PlayerController->SetControlRotation(ViewRotation);
			}
			if (NowSeconds < MeasureFromSeconds)
			{
				return true;
			}
			if (PreviousSeconds > 0.0)
			{
				FrameMilliseconds.Add((NowSeconds - PreviousSeconds) * 1000.0);
				GameThreadTotal += FPlatformTime::ToMilliseconds(GGameThreadTime);
				RenderThreadTotal += FPlatformTime::ToMilliseconds(GRenderThreadTime);
				GpuTotal += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
			}
			PreviousSeconds = NowSeconds;
			if (NowSeconds < MeasureUntilSeconds || FrameMilliseconds.Num() == 0)
			{
				return true;
			}

			double TotalMilliseconds = 0.0;
			for (const double Milliseconds : FrameMilliseconds)
			{
				TotalMilliseconds += Milliseconds;
			}
			FrameMilliseconds.Sort();
			const int32 FrameCount = FrameMilliseconds.Num();
			FVector2D ViewportSize = FVector2D::ZeroVector;
			if (GEngine && GEngine->GameViewport)
			{
				GEngine->GameViewport->GetViewportSize(ViewportSize);
			}
			const IConsoleVariable* ScreenPercentage = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
			const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
			const FString Result = FString::Printf(
				TEXT("build=%s frames=%d average_fps=%.1f average_ms=%.2f median_ms=%.2f slowest_1_percent_ms=%.2f game_thread_ms=%.2f render_thread_ms=%.2f gpu_ms=%.2f viewport=%.0fx%.0f screen_percentage=%.0f shadow_quality=%d pawn=%s\n"),
				LexToString(FApp::GetBuildConfiguration()), FrameCount, FrameCount * 1000.0 / TotalMilliseconds, TotalMilliseconds / FrameCount,
				FrameMilliseconds[FrameCount / 2], FrameMilliseconds[FMath::Min(FrameCount - 1, FrameCount * 99 / 100)],
				GameThreadTotal / FrameCount, RenderThreadTotal / FrameCount, GpuTotal / FrameCount, ViewportSize.X, ViewportSize.Y,
				ScreenPercentage ? ScreenPercentage->GetFloat() : 0.f, Scalability::GetQualityLevels().ShadowQuality,
				PlayerPawn ? *PlayerPawn->GetClass()->GetName() : TEXT("none"));
			FFileHelper::SaveStringToFile(Result, *ResultPath);
			FPlatformMisc::RequestExit(false, TEXT("Measured"));
			return false;
		}), 0.f);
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

		int32 ScreenshotCount = 1;
		FParse::Value(FCommandLine::Get(), TEXT("ScreenshotCount="), ScreenshotCount);
		FString KeyList;
		FParse::Value(FCommandLine::Get(), TEXT("PressKeys="), KeyList);
		TArray<FString> KeysToPress;
		KeyList.ParseIntoArray(KeysToPress, TEXT("+"));

		FString PersonToVisit;
		FParse::Value(FCommandLine::Get(), TEXT("VisitPerson="), PersonToVisit);

		// Real time, not game time, so a slow first minute (shaders compiling) still ends in a picture.
		const double StartRealSeconds = FPlatformTime::Seconds();
		double ShotAtSeconds = StartRealSeconds + FMath::Max(ScreenshotDelaySeconds, 1.f);
		double NextActionAtSeconds = ShotAtSeconds - 2.0;
		TWeakObjectPtr<UWorld> WeakWorld = World;
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
			[WeakWorld, ShotAtSeconds, NextActionAtSeconds, ScreenshotCount, ViewRotation, PersonToVisit, KeysToPress](float) mutable
			{
				const double NowSeconds = FPlatformTime::Seconds();
				if (UWorld* TickWorld = WeakWorld.Get())
				{
					if (APlayerController* PlayerController = TickWorld->GetFirstPlayerController())
					{
						if (!PlayerController->IsLookInputIgnored())
						{
							PlayerController->SetIgnoreLookInput(true);
						}
						PlayerController->SetControlRotation(ViewRotation);
						AMedievalCharacter* PlayerCharacter = Cast<AMedievalCharacter>(PlayerController->GetPawn());
						if (PlayerCharacter && !PersonToVisit.IsEmpty() && NowSeconds >= NextActionAtSeconds)
						{
							for (TActorIterator<AMedievalNPC> PersonIterator(TickWorld); PersonIterator; ++PersonIterator)
							{
								if (PersonIterator->DisplayName.Contains(PersonToVisit))
								{
									const FVector InFront = PersonIterator->GetActorLocation() + PersonIterator->GetActorForwardVector() * 220.f;
									PlayerCharacter->TeleportTo(InFront, (-PersonIterator->GetActorForwardVector()).Rotation());
									ViewRotation.Yaw += PersonIterator->GetActorRotation().Yaw + 180.f;
									PersonIterator->Interact(PlayerCharacter);
									break;
								}
							}
							PersonToVisit.Reset();
						}
						if (PlayerCharacter && KeysToPress.Num() > 0 && NowSeconds >= NextActionAtSeconds)
						{
							PlayerController->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(*KeysToPress[0]), IE_Pressed, 1.f));
							KeysToPress.RemoveAt(0);
							NextActionAtSeconds = NowSeconds + 1.0;
						}
					}
				}

				if (ScreenshotCount > 0 && NowSeconds >= ShotAtSeconds && WeakWorld.IsValid())
				{
					const FString ScreenshotPath = FPaths::ScreenShotDir() / FString::Printf(TEXT("MedievalPOC_%s.png"), *FDateTime::Now().ToString(TEXT("%Y.%m.%d-%H.%M.%S.%s")));
					FScreenshotRequest::RequestScreenshot(ScreenshotPath, /*bShowUI=*/false, /*bAddFilenameSuffix=*/false);
					const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(WeakWorld.Get(), 0);
					UE_LOG(LogTemp, Display, TEXT("AutoScreenshot: saving %s (frame took %.1f ms, player speed %.0f cm/s, height %.0f cm)"), *ScreenshotPath, FApp::GetDeltaTime() * 1000.0,
						PlayerPawn ? PlayerPawn->GetVelocity().Size2D() : 0.0, PlayerPawn ? PlayerPawn->GetActorLocation().Z : 0.0);
					--ScreenshotCount;
					ShotAtSeconds = NowSeconds + (ScreenshotCount > 0 ? 0.5 : 4.0);
					return true;
				}
				if (ScreenshotCount <= 0 && NowSeconds >= ShotAtSeconds)
				{
					FPlatformMisc::RequestExit(false, TEXT("AutoScreenshot"));
					return false;
				}
				return true;
			}), 0.f);
	}
}
