#include "MedievalGameMode.h"

#include "EngineUtils.h"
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

	for (TActorIterator<AMedievalWorldGenerator> It(World); It; ++It)
	{
		Generator = *It;
		break;
	}
	if (!Generator)
	{
		Generator = World->SpawnActor<AMedievalWorldGenerator>(AMedievalWorldGenerator::StaticClass(), FTransform::Identity, Params);
	}
	if (Generator)
	{
		Generator->Generate();
	}

	bool bHasSky = false;
	for (TActorIterator<AMedievalSky> It(World); It; ++It)
	{
		bHasSky = true;
		break;
	}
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
