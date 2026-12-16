#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MedievalAssets.h"
#include "MedievalWorldGenerator.generated.h"

class APlayerStart;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

/**
 * Builds the whole map at runtime: low-poly terrain, a lake, a village, a hilltop castle,
 * ruins, forests and rocks, plus the NPCs, chests, gate and relic.
 * Buildings and nature are instanced basic shapes, batched by shape and colour.
 */
UCLASS()
class MEDIEVALPOC_API AMedievalWorldGenerator : public AActor
{
	GENERATED_BODY()

public:
	AMedievalWorldGenerator();

	/** Builds everything once. Safe to call again; later calls do nothing. */
	void Generate();

	APlayerStart* GetPlayerStart() const { return PlayerStart; }

	UPROPERTY(EditAnywhere, Category = "World")
	int32 Seed = 1211;

	UPROPERTY(EditAnywhere, Category = "World")
	int32 TreeCount = 2600;

	UPROPERTY(EditAnywhere, Category = "World")
	int32 BushCount = 1200;

	UPROPERTY(EditAnywhere, Category = "World")
	int32 RockCount = 350;

private:
	void BuildTerrain();
	void BuildWaterAndBounds();
	void BuildVillage(FRandomStream& Rng);
	void BuildCastle();
	void BuildRuins(FRandomStream& Rng);
	void ScatterNature(FRandomStream& Rng);
	void SpawnWildChests(FRandomStream& Rng);
	void SpawnPlayerStart();

	/** Marks the village as the area where people can find their way around obstacles. */
	void AddVillageNavigation();

	void AddHouse(const FVector& Ground, float Yaw, float Width, float Length, FRandomStream& Rng);
	void AddMarketStall(const FVector& Ground, float Yaw, const FLinearColor& Cloth);
	void AddWell(const FVector& Ground);
	void AddTower(const FVector& Ground, float Radius, float Height, const FLinearColor& RoofColor);
	void AddMerlons(const FVector& Start, const FVector& End, float TopZ, const FVector& Outward, float WallThickness);

	UInstancedStaticMeshComponent* GetISM(EMedievalShape Shape, const FLinearColor& Color, bool bCollision);

	/** Size is in cm (the basic shapes are 100 cm, so Size / 100 is the scale). */
	void AddShape(EMedievalShape Shape, const FVector& Center, const FVector& Size, const FQuat& Rotation, const FLinearColor& Color, bool bCollision = true);
	void AddBox(const FVector& Center, const FVector& Size, const FQuat& Rotation, const FLinearColor& Color, bool bCollision = true)
	{
		AddShape(EMedievalShape::Cube, Center, Size, Rotation, Color, bCollision);
	}

	template <typename T, typename InitFunc>
	T* SpawnGameplayActor(const FVector& Location, const FRotator& Rotation, InitFunc&& Init);

	void SpawnChest(const FVector& Ground, float Yaw, int32 Gold);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UProceduralMeshComponent>> TerrainChunks;

	UPROPERTY(Transient)
	TMap<FString, TObjectPtr<UInstancedStaticMeshComponent>> InstancedMeshes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> TerrainMaterials;

	UPROPERTY(Transient)
	TObjectPtr<APlayerStart> PlayerStart;

	bool bGenerated = false;
};
