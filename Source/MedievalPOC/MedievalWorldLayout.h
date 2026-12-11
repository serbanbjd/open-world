#pragma once

#include "CoreMinimal.h"

/** Which colour a terrain triangle gets. */
enum class ETerrainSurface : uint8
{
	Grass = 0,
	Dirt,
	Sand,
	Rock,
	Snow,
	Count
};

/**
 * The layout of the whole map in one place: a deterministic height function plus the
 * positions of the village, castle, lake, ruins and the road between them.
 * Units are centimetres; +X is north and +Y is east.
 */
namespace MedievalWorld
{
	/** The map is 2.4 km x 2.4 km, centred on the origin. */
	constexpr float HalfSize = 120000.f;
	constexpr int32 GridQuads = 384;
	constexpr int32 ChunkQuads = 32;
	constexpr float QuadSize = (HalfSize * 2.f) / GridQuads;
	constexpr float WaterLevel = 0.f;

	constexpr float CastleHalfSize = 3000.f;
	constexpr float CastleWallHeight = 1000.f;
	constexpr float CastleWallThickness = 250.f;
	constexpr float CastleGateWidth = 700.f;
	constexpr float CastleGateHeight = 550.f;

	MEDIEVALPOC_API FVector2D VillageCenter();
	MEDIEVALPOC_API FVector2D CastleCenter();
	MEDIEVALPOC_API FVector2D LakeCenter();
	MEDIEVALPOC_API FVector2D RuinsCenter();

	MEDIEVALPOC_API float VillageHeight();
	MEDIEVALPOC_API float CastleHeight();
	MEDIEVALPOC_API float RuinsHeight();

	/** Terrain height at a point. Pure and thread-safe. */
	MEDIEVALPOC_API float GetHeight(float X, float Y);
	MEDIEVALPOC_API FVector GetGroundPoint(float X, float Y);
	MEDIEVALPOC_API FVector GetNormal(float X, float Y);

	MEDIEVALPOC_API const TArray<FVector2D>& GetRoadPoints();
	MEDIEVALPOC_API float DistanceToRoad(float X, float Y);

	MEDIEVALPOC_API bool IsInsideCastle(float X, float Y, float Margin = 0.f);
	MEDIEVALPOC_API ETerrainSurface ClassifySurface(const FVector& Center, const FVector& Normal);
}
