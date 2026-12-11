#include "MedievalWorldLayout.h"

namespace
{
	float Fbm(float X, float Y, int32 Octaves)
	{
		float Sum = 0.f;
		float Amp = 1.f;
		float Freq = 1.f;
		float Norm = 0.f;
		for (int32 i = 0; i < Octaves; ++i)
		{
			Sum += Amp * FMath::PerlinNoise2D(FVector2D(X * Freq + 31.7f * i, Y * Freq - 17.3f * i));
			Norm += Amp;
			Amp *= 0.5f;
			Freq *= 2.03f;
		}
		return Sum / Norm;
	}

	float Dist2D(float X, float Y, const FVector2D& C)
	{
		return FMath::Sqrt(FMath::Square(X - (float)C.X) + FMath::Square(Y - (float)C.Y));
	}

	float Gauss(float X, float Y, const FVector2D& C, float Sigma)
	{
		const float D2 = FMath::Square(X - (float)C.X) + FMath::Square(Y - (float)C.Y);
		return FMath::Exp(-D2 / (2.f * Sigma * Sigma));
	}

	/** The natural landscape before any flattening for settlements. */
	float RawHeight(float X, float Y)
	{
		using namespace MedievalWorld;

		float H = 900.f;
		H += Fbm(X / 70000.f + 3.1f, Y / 70000.f + 7.7f, 3) * 4000.f;   // rolling hills
		H += Fbm(X / 15000.f + 50.f, Y / 15000.f + 50.f, 3) * 450.f;    // small bumps
		H += Gauss(X, Y, CastleCenter(), 21000.f) * 5000.f;              // the castle hill
		H -= Gauss(X, Y, LakeCenter(), 12000.f) * 5500.f;                // the lake basin

		// A ring of mountains closes off the map.
		const float Edge = FMath::Max(FMath::Abs(X), FMath::Abs(Y)) / HalfSize;
		const float Mountain = FMath::SmoothStep(0.74f, 1.0f, Edge);
		H += Mountain * (15000.f + Fbm(X / 12000.f, Y / 12000.f, 4) * 6000.f);
		return H;
	}

	void Flatten(float& H, float X, float Y, const FVector2D& C, float Inner, float Outer, float Target)
	{
		const float T = 1.f - FMath::SmoothStep(Inner, Outer, Dist2D(X, Y, C));
		H = FMath::Lerp(H, Target, T);
	}

	float DistToSegment(const FVector2D& P, const FVector2D& A, const FVector2D& B)
	{
		const FVector2D AB = B - A;
		const double LenSq = AB.SizeSquared();
		const double T = LenSq > 0.0 ? FMath::Clamp(FVector2D::DotProduct(P - A, AB) / LenSq, 0.0, 1.0) : 0.0;
		return (float)FVector2D::Distance(P, A + AB * T);
	}
}

FVector2D MedievalWorld::VillageCenter() { return FVector2D(-38000.f, -30000.f); }
FVector2D MedievalWorld::CastleCenter()  { return FVector2D(52000.f, 45000.f); }
FVector2D MedievalWorld::LakeCenter()    { return FVector2D(-15000.f, 52000.f); }
FVector2D MedievalWorld::RuinsCenter()   { return FVector2D(25000.f, -45000.f); }

float MedievalWorld::VillageHeight()
{
	static const float H = FMath::Max(RawHeight((float)VillageCenter().X, (float)VillageCenter().Y), 400.f);
	return H;
}

float MedievalWorld::CastleHeight()
{
	static const float H = RawHeight((float)CastleCenter().X, (float)CastleCenter().Y);
	return H;
}

float MedievalWorld::RuinsHeight()
{
	static const float H = FMath::Max(RawHeight((float)RuinsCenter().X, (float)RuinsCenter().Y), 300.f);
	return H;
}

const TArray<FVector2D>& MedievalWorld::GetRoadPoints()
{
	static const TArray<FVector2D> Points = {
		VillageCenter(),
		FVector2D(-8000.f, -6000.f),
		FVector2D(30000.f, 32000.f),
		FVector2D(CastleCenter().X - CastleHalfSize - 5000.f, CastleCenter().Y),
		FVector2D(CastleCenter().X - CastleHalfSize - 100.f, CastleCenter().Y),
	};
	return Points;
}

float MedievalWorld::DistanceToRoad(float X, float Y)
{
	const TArray<FVector2D>& Pts = GetRoadPoints();
	const FVector2D P(X, Y);
	float Best = TNumericLimits<float>::Max();
	for (int32 i = 0; i + 1 < Pts.Num(); ++i)
	{
		Best = FMath::Min(Best, DistToSegment(P, Pts[i], Pts[i + 1]));
	}
	return Best;
}

float MedievalWorld::GetHeight(float X, float Y)
{
	float H = RawHeight(X, Y);

	// Keep the road out of the water and a little smoother.
	const float RoadT = 1.f - FMath::SmoothStep(300.f, 1500.f, DistanceToRoad(X, Y));
	if (RoadT > 0.f)
	{
		H = FMath::Lerp(H, FMath::Max(H, WaterLevel + 300.f), RoadT);
	}

	// Flat ground for the places people built on.
	Flatten(H, X, Y, VillageCenter(), 9000.f, 15000.f, VillageHeight());
	Flatten(H, X, Y, CastleCenter(), 5200.f, 10000.f, CastleHeight());
	Flatten(H, X, Y, RuinsCenter(), 2200.f, 4500.f, RuinsHeight());
	return H;
}

FVector MedievalWorld::GetGroundPoint(float X, float Y)
{
	return FVector(X, Y, GetHeight(X, Y));
}

FVector MedievalWorld::GetNormal(float X, float Y)
{
	constexpr float S = 100.f;
	const float DX = GetHeight(X + S, Y) - GetHeight(X - S, Y);
	const float DY = GetHeight(X, Y + S) - GetHeight(X, Y - S);
	return FVector(-DX, -DY, 2.f * S).GetSafeNormal();
}

bool MedievalWorld::IsInsideCastle(float X, float Y, float Margin)
{
	const FVector2D C = CastleCenter();
	return FMath::Abs(X - (float)C.X) < CastleHalfSize + Margin && FMath::Abs(Y - (float)C.Y) < CastleHalfSize + Margin;
}

ETerrainSurface MedievalWorld::ClassifySurface(const FVector& Center, const FVector& Normal)
{
	const float X = (float)Center.X;
	const float Y = (float)Center.Y;
	const float Z = (float)Center.Z;

	if (IsInsideCastle(X, Y, 200.f) || Dist2D(X, Y, VillageCenter()) < 2600.f || DistanceToRoad(X, Y) < 500.f)
	{
		return ETerrainSurface::Dirt;
	}
	if (Dist2D(X, Y, RuinsCenter()) < 1400.f)
	{
		return ETerrainSurface::Rock;
	}
	if (Z < WaterLevel + 120.f)
	{
		return ETerrainSurface::Sand;
	}
	if (Z > 9500.f + FMath::PerlinNoise2D(FVector2D(X / 8000.f, Y / 8000.f)) * 1500.f)
	{
		return ETerrainSurface::Snow;
	}
	if (Normal.Z < 0.8f)
	{
		return ETerrainSurface::Rock;
	}
	return ETerrainSurface::Grass;
}
