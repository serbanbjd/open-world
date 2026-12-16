#include "MedievalWorldGenerator.h"

#include "Async/ParallelFor.h"
#include "CastleGate.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/BrushComponent.h"
#include "MedievalNPC.h"
#include "NavigationSystem.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "PhysicsEngine/BodySetup.h"
#include "MedievalWorldLayout.h"
#include "ProceduralMeshComponent.h"
#include "RelicPickup.h"
#include "TreasureChest.h"

using namespace MedievalWorld;

namespace
{
	const FQuat YawQuat(float YawDegrees)
	{
		return FQuat(FVector::UpVector, FMath::DegreesToRadians(YawDegrees));
	}

	float YawTowards(const FVector2D& From, const FVector2D& To)
	{
		return FMath::RadiansToDegrees(FMath::Atan2((float)(To.Y - From.Y), (float)(To.X - From.X)));
	}

	constexpr float NPCHalfHeight = 90.f;

	/** Width of the area around the village square where people can walk, in cm. */
	constexpr float VillageNavigationSize = 8000.f;
}

AMedievalWorldGenerator::AMedievalWorldGenerator()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Root);
}

void AMedievalWorldGenerator::Generate()
{
	if (bGenerated)
	{
		return;
	}
	bGenerated = true;

	const double StartTime = FPlatformTime::Seconds();
	FRandomStream Rng(Seed);

	BuildTerrain();
	BuildWaterAndBounds();
	BuildVillage(Rng);
	BuildCastle();
	BuildRuins(Rng);
	ScatterNature(Rng);
	SpawnWildChests(Rng);
	SpawnPlayerStart();
	AddVillageNavigation();

	UE_LOG(LogTemp, Log, TEXT("MedievalPOC: world generated in %.2f s (%d instanced mesh batches)."),
		FPlatformTime::Seconds() - StartTime, InstancedMeshes.Num());
}

void AMedievalWorldGenerator::AddVillageNavigation()
{
	const FVector2D Center = VillageCenter();
	const FVector Location(Center.X, Center.Y, GetHeight((float)Center.X, (float)Center.Y));
	ANavMeshBoundsVolume* NavigationArea = GetWorld()->SpawnActor<ANavMeshBoundsVolume>(Location, FRotator::ZeroRotator);
	if (!NavigationArea)
	{
		return;
	}

	// The editor normally gives a volume its size. Here it gets a plain box instead.
	UBrushComponent* AreaComponent = NavigationArea->GetBrushComponent();
	AreaComponent->BrushBodySetup = NewObject<UBodySetup>(AreaComponent);
	AreaComponent->BrushBodySetup->AggGeom.BoxElems.Add(FKBoxElem(VillageNavigationSize, VillageNavigationSize, 2000.f));
	AreaComponent->UpdateBounds();

	if (UNavigationSystemV1* NavigationSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		NavigationSystem->OnNavigationBoundsUpdated(NavigationArea);
	}
}

// ---------------------------------------------------------------------------------------------
// Building blocks
// ---------------------------------------------------------------------------------------------

UInstancedStaticMeshComponent* AMedievalWorldGenerator::GetISM(EMedievalShape Shape, const FLinearColor& Color, bool bCollision)
{
	const FString Key = FString::Printf(TEXT("%d|%s|%d"), (int32)Shape, *Color.ToString(), bCollision ? 1 : 0);
	if (TObjectPtr<UInstancedStaticMeshComponent>* Found = InstancedMeshes.Find(Key))
	{
		return Found->Get();
	}

	UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(this);
	ISM->SetupAttachment(Root);
	ISM->SetMobility(EComponentMobility::Movable);
	ISM->SetStaticMesh(MedievalAssets::GetShape(Shape));
	ISM->SetMaterial(0, MedievalAssets::MakeColorMaterial(ISM, Color));
	ISM->SetCollisionProfileName(bCollision ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
	ISM->RegisterComponent();
	AddInstanceComponent(ISM);

	InstancedMeshes.Add(Key, ISM);
	return ISM;
}

void AMedievalWorldGenerator::AddShape(EMedievalShape Shape, const FVector& Center, const FVector& Size, const FQuat& Rotation, const FLinearColor& Color, bool bCollision)
{
	GetISM(Shape, Color, bCollision)->AddInstance(FTransform(Rotation, Center, Size / 100.f), /*bWorldSpace=*/true);
}

template <typename T, typename InitFunc>
T* AMedievalWorldGenerator::SpawnGameplayActor(const FVector& Location, const FRotator& Rotation, InitFunc&& Init)
{
	const FTransform Transform(Rotation, Location);
	T* Actor = GetWorld()->SpawnActorDeferred<T>(T::StaticClass(), Transform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Actor)
	{
		Init(Actor);
		Actor->FinishSpawning(Transform);
	}
	return Actor;
}

void AMedievalWorldGenerator::SpawnChest(const FVector& Ground, float Yaw, int32 Gold)
{
	SpawnGameplayActor<ATreasureChest>(Ground, FRotator(0.f, Yaw, 0.f), [Gold](ATreasureChest* Chest)
	{
		Chest->GoldAmount = Gold;
	});
}

// ---------------------------------------------------------------------------------------------
// Terrain
// ---------------------------------------------------------------------------------------------

void AMedievalWorldGenerator::BuildTerrain()
{
	const int32 N = GridQuads + 1;
	TArray<float> Heights;
	Heights.SetNumUninitialized(N * N);
	ParallelFor(N, [&Heights, N](int32 GY)
	{
		for (int32 GX = 0; GX < N; ++GX)
		{
			Heights[GY * N + GX] = GetHeight(-HalfSize + GX * QuadSize, -HalfSize + GY * QuadSize);
		}
	});

	auto Vertex = [&Heights, N](int32 GX, int32 GY)
	{
		return FVector(-HalfSize + GX * QuadSize, -HalfSize + GY * QuadSize, Heights[GY * N + GX]);
	};

	const FLinearColor SurfaceColors[(int32)ETerrainSurface::Count] = {
		MedievalColors::Grass, MedievalColors::Dirt, MedievalColors::Sand, MedievalColors::Rock, MedievalColors::Snow
	};
	TerrainMaterials.Reset();
	for (const FLinearColor& Color : SurfaceColors)
	{
		TerrainMaterials.Add(MedievalAssets::MakeColorMaterial(this, Color));
	}

	struct FSection
	{
		TArray<FVector> Vertices;
		TArray<int32> Triangles;
		TArray<FVector> Normals;
		TArray<FVector2D> UVs;
	};

	const int32 Chunks = GridQuads / ChunkQuads;
	for (int32 CY = 0; CY < Chunks; ++CY)
	{
		for (int32 CX = 0; CX < Chunks; ++CX)
		{
			FSection Sections[(int32)ETerrainSurface::Count];

			// Flat-shaded: every triangle has its own three vertices, which gives the low-poly look
			// and lets each triangle pick its own surface colour.
			auto AddTriangle = [&Sections](const FVector& A, const FVector& B, const FVector& C)
			{
				const FVector Normal = FVector::CrossProduct(C - A, B - A).GetSafeNormal();
				const ETerrainSurface Surface = ClassifySurface((A + B + C) / 3.f, Normal);
				FSection& S = Sections[(int32)Surface];
				const int32 Base = S.Vertices.Num();
				for (const FVector& P : { A, B, C })
				{
					S.Vertices.Add(P);
					S.Normals.Add(Normal);
					S.UVs.Add(FVector2D(P.X / 800.f, P.Y / 800.f));
				}
				S.Triangles.Add(Base);
				S.Triangles.Add(Base + 1);
				S.Triangles.Add(Base + 2);
			};

			for (int32 QY = 0; QY < ChunkQuads; ++QY)
			{
				for (int32 QX = 0; QX < ChunkQuads; ++QX)
				{
					const int32 GX = CX * ChunkQuads + QX;
					const int32 GY = CY * ChunkQuads + QY;
					const FVector P00 = Vertex(GX, GY);
					const FVector P10 = Vertex(GX + 1, GY);
					const FVector P01 = Vertex(GX, GY + 1);
					const FVector P11 = Vertex(GX + 1, GY + 1);
					// Winding chosen so the faces point up (same convention as the engine's GenerateBoxMesh).
					AddTriangle(P00, P01, P10);
					AddTriangle(P10, P01, P11);
				}
			}

			UProceduralMeshComponent* Chunk = NewObject<UProceduralMeshComponent>(this, *FString::Printf(TEXT("Terrain_%d_%d"), CX, CY));
			Chunk->bUseAsyncCooking = false;
			Chunk->SetupAttachment(Root);
			Chunk->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

			for (int32 S = 0; S < (int32)ETerrainSurface::Count; ++S)
			{
				if (Sections[S].Vertices.Num() == 0)
				{
					continue;
				}
				Chunk->CreateMeshSection_LinearColor(S, Sections[S].Vertices, Sections[S].Triangles, Sections[S].Normals,
					Sections[S].UVs, TArray<FLinearColor>(), TArray<FProcMeshTangent>(), /*bCreateCollision=*/true);
				Chunk->SetMaterial(S, TerrainMaterials[S]);
			}
			// Register last: navigation reads a component's ground when it is registered, and an empty mesh has none.
			Chunk->RegisterComponent();
			AddInstanceComponent(Chunk);
			TerrainChunks.Add(Chunk);
		}
	}
}

void AMedievalWorldGenerator::BuildWaterAndBounds()
{
	// One big water plane at sea level; it shows wherever the terrain dips below it (the lake).
	AddShape(EMedievalShape::Plane, FVector(0.f, 0.f, WaterLevel), FVector(HalfSize * 2.2f, HalfSize * 2.2f, 100.f),
		FQuat::Identity, MedievalColors::Water, false);

	// Invisible walls just inside the mountain ring.
	const float Edge = HalfSize * 0.95f;
	const float WallHalfHeight = 60000.f;
	const FVector Positions[] = { FVector(Edge, 0, 0), FVector(-Edge, 0, 0), FVector(0, Edge, 0), FVector(0, -Edge, 0) };
	const FVector Extents[] = { FVector(500, HalfSize, WallHalfHeight), FVector(500, HalfSize, WallHalfHeight),
		FVector(HalfSize, 500, WallHalfHeight), FVector(HalfSize, 500, WallHalfHeight) };
	for (int32 i = 0; i < 4; ++i)
	{
		UBoxComponent* Wall = NewObject<UBoxComponent>(this);
		Wall->SetupAttachment(Root);
		Wall->SetBoxExtent(Extents[i]);
		Wall->SetRelativeLocation(Positions[i]);
		Wall->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Wall->SetHiddenInGame(true);
		Wall->RegisterComponent();
		AddInstanceComponent(Wall);
	}
}

// ---------------------------------------------------------------------------------------------
// Village
// ---------------------------------------------------------------------------------------------

void AMedievalWorldGenerator::AddHouse(const FVector& Ground, float Yaw, float Width, float Length, FRandomStream& Rng)
{
	// Local frame: the door faces +X, Width runs along Y, Length along X.
	const FQuat Q = YawQuat(Yaw);
	auto P = [&](float X, float Y, float Z) { return Ground + Q.RotateVector(FVector(X, Y, Z)); };

	const float H = Rng.FRandRange(320.f, 420.f);
	const float W = Width;
	const float L = Length;
	const FLinearColor WallColor = Rng.FRand() < 0.5f ? MedievalColors::Plaster : MedievalColors::PlasterWarm;
	const float RoofPick = Rng.FRand();
	const FLinearColor RoofColor = RoofPick < 0.5f ? MedievalColors::RoofThatch : (RoofPick < 0.8f ? MedievalColors::RoofRed : MedievalColors::RoofSlate);

	// Foundation and walls (the box is solid; houses are not enterable in this POC).
	AddBox(P(0, 0, 0), FVector(L + 40.f, W + 40.f, 120.f), Q, MedievalColors::Stone);
	AddBox(P(0, 0, H * 0.5f), FVector(L, W, H), Q, WallColor);

	// Timber frame.
	for (float SX : { -1.f, 1.f })
	{
		for (float SY : { -1.f, 1.f })
		{
			AddBox(P(SX * L * 0.5f, SY * W * 0.5f, H * 0.5f), FVector(36.f, 36.f, H), Q, MedievalColors::Timber, false);
		}
		AddBox(P(SX * L * 0.5f, 0, H - 15.f), FVector(36.f, W, 30.f), Q, MedievalColors::Timber, false);
		AddBox(P(0, SX * W * 0.5f, H - 15.f), FVector(L, 36.f, 30.f), Q, MedievalColors::Timber, false);
		AddBox(P(0, SX * W * 0.5f, H * 0.5f), FVector(L, 30.f, 24.f), Q, MedievalColors::Timber, false);
	}

	// Door and windows.
	AddBox(P(L * 0.5f + 6.f, 0, 115.f), FVector(14.f, 130.f, 230.f), Q, MedievalColors::Door, false);
	if (W >= 560.f)
	{
		for (float SY : { -1.f, 1.f })
		{
			AddBox(P(L * 0.5f + 6.f, SY * (W * 0.5f - 110.f), 230.f), FVector(14.f, 90.f, 90.f), Q, MedievalColors::Window, false);
		}
	}
	for (float SY : { -1.f, 1.f })
	{
		AddBox(P(0, SY * (W * 0.5f + 6.f), H * 0.68f), FVector(110.f, 14.f, 80.f), Q, MedievalColors::Window, false);
	}

	// Gable: a cube turned 45 degrees about X fills the triangle under a 45-degree roof.
	const float GableSide = W * UE_INV_SQRT_2;
	AddBox(P(0, 0, H), FVector(L, GableSide, GableSide), Q * FQuat(FVector::ForwardVector, UE_PI * 0.25f), WallColor);

	// Two roof panels at 45 degrees, with overhang.
	const float PanelWidth = W * UE_INV_SQRT_2 + 70.f;
	const float Thickness = 24.f;
	for (float S : { -1.f, 1.f })
	{
		const FQuat Tilt(FVector::ForwardVector, -S * UE_PI * 0.25f);
		const FVector Outward(0.f, S * UE_INV_SQRT_2, UE_INV_SQRT_2);
		const FVector Local = FVector(0.f, S * W * 0.25f, H + W * 0.25f) + Outward * (Thickness * 0.5f);
		AddBox(Ground + Q.RotateVector(Local), FVector(L + 80.f, PanelWidth, Thickness), Q * Tilt, RoofColor);
	}

	if (Rng.FRand() < 0.5f)
	{
		AddBox(P(-L * 0.25f, W * 0.22f, H + W * 0.4f), FVector(60.f, 60.f, W * 0.55f), Q, MedievalColors::Stone);
	}
}

void AMedievalWorldGenerator::AddWell(const FVector& G)
{
	AddShape(EMedievalShape::Cylinder, G + FVector(0, 0, 50), FVector(260, 260, 100), FQuat::Identity, MedievalColors::Stone);
	AddShape(EMedievalShape::Cylinder, G + FVector(0, 0, 96), FVector(200, 200, 10), FQuat::Identity, MedievalColors::Water, false);
	for (float S : { -1.f, 1.f })
	{
		AddBox(G + FVector(0, S * 115.f, 170.f), FVector(20, 20, 240), FQuat::Identity, MedievalColors::Timber);
		const FQuat Tilt(FVector::ForwardVector, -S * UE_PI * 0.25f);
		AddBox(G + FVector(0, S * 65.f, 320.f), FVector(220, 190, 12), Tilt, MedievalColors::RoofThatch, false);
	}
	AddShape(EMedievalShape::Cylinder, G + FVector(0, 0, 230), FVector(14, 14, 230), FQuat(FVector::ForwardVector, UE_PI * 0.5f), MedievalColors::Timber, false);
}

void AMedievalWorldGenerator::AddMarketStall(const FVector& G, float Yaw, const FLinearColor& Cloth)
{
	const FQuat Q = YawQuat(Yaw);
	auto P = [&](float X, float Y, float Z) { return G + Q.RotateVector(FVector(X, Y, Z)); };

	AddBox(P(0, 0, 50), FVector(120, 260, 100), Q, MedievalColors::Timber);
	for (float SX : { -1.f, 1.f })
	{
		for (float SY : { -1.f, 1.f })
		{
			AddBox(P(SX * 60.f, SY * 125.f, 130.f), FVector(14, 14, 260), Q, MedievalColors::Timber, false);
		}
	}
	AddBox(P(0, 0, 265), FVector(190, 310, 10), Q * FQuat(FVector::RightVector, FMath::DegreesToRadians(-12.f)), Cloth, false);

	// Goods on the counter.
	AddShape(EMedievalShape::Sphere, P(10, -70, 115), FVector(40, 40, 40), Q, MedievalColors::ClothRed, false);
	AddShape(EMedievalShape::Sphere, P(-10, -30, 115), FVector(40, 40, 40), Q, MedievalColors::LeafAlt, false);
	AddBox(P(0, 60, 120), FVector(60, 80, 40), Q, MedievalColors::Hay, false);
}

void AMedievalWorldGenerator::BuildVillage(FRandomStream& Rng)
{
	const FVector2D VC = VillageCenter();
	const float VZ = VillageHeight();
	const FVector Center(VC.X, VC.Y, VZ);
	const TArray<FVector2D>& Road = GetRoadPoints();
	const float RoadAngle = YawTowards(Road[0], Road[1]);

	AddWell(Center);

	// Two rings of houses facing the square, leaving a gap where the road comes in.
	struct FRing { int32 Count; float MinRadius; float MaxRadius; float AngleOffset; };
	const FRing Rings[] = { { 12, 4300.f, 5200.f, 0.f }, { 9, 7000.f, 7800.f, 20.f } };
	for (const FRing& Ring : Rings)
	{
		for (int32 i = 0; i < Ring.Count; ++i)
		{
			const float Angle = Ring.AngleOffset + i * (360.f / Ring.Count) + Rng.FRandRange(-6.f, 6.f);
			if (FMath::Abs(FMath::FindDeltaAngleDegrees(Angle, RoadAngle)) < 22.f)
			{
				continue;
			}
			const float Radius = Rng.FRandRange(Ring.MinRadius, Ring.MaxRadius);
			const FVector2D Pos = VC + FVector2D(FMath::Cos(FMath::DegreesToRadians(Angle)), FMath::Sin(FMath::DegreesToRadians(Angle))) * Radius;
			AddHouse(FVector(Pos.X, Pos.Y, VZ), Angle + 180.f, Rng.FRandRange(520.f, 680.f), Rng.FRandRange(700.f, 980.f), Rng);

			// Some clutter beside the houses.
			if (Rng.FRand() < 0.6f)
			{
				const FVector2D Side = VC + FVector2D(FMath::Cos(FMath::DegreesToRadians(Angle + 7.f)), FMath::Sin(FMath::DegreesToRadians(Angle + 7.f))) * (Radius - 300.f);
				if (Rng.FRand() < 0.5f)
				{
					AddShape(EMedievalShape::Cylinder, FVector(Side.X, Side.Y, VZ + 60.f), FVector(120, 120, 120),
						FQuat(FVector::RightVector, UE_PI * 0.5f) * YawQuat(Rng.FRandRange(0.f, 180.f)), MedievalColors::Hay);
				}
				else
				{
					AddBox(FVector(Side.X, Side.Y, VZ + 40.f), FVector(80, 80, 80), YawQuat(Rng.FRandRange(0.f, 90.f)), MedievalColors::Timber);
				}
			}
		}
	}

	// Market stalls around the well, away from the road.
	const FLinearColor Cloths[] = { MedievalColors::ClothRed, MedievalColors::ClothBlue, MedievalColors::ClothGreen };
	for (int32 i = 0; i < 3; ++i)
	{
		const float Angle = RoadAngle + 120.f + i * 60.f;
		const FVector2D Pos = VC + FVector2D(FMath::Cos(FMath::DegreesToRadians(Angle)), FMath::Sin(FMath::DegreesToRadians(Angle))) * 1900.f;
		AddMarketStall(FVector(Pos.X, Pos.Y, VZ), Angle + 180.f, Cloths[i]);
	}

	// People.
	SpawnGameplayActor<AMedievalNPC>(Center + FVector(350.f, 250.f, NPCHalfHeight), FRotator(0.f, YawTowards(FVector2D(350, 250), FVector2D(1300, 1000)), 0.f),
		[](AMedievalNPC* NPC)
		{
			NPC->NPCRole = ENPCRole::Elder;
			NPC->DisplayName = TEXT("Elder Maren");
			NPC->PersonName = TEXT("Maren");
			NPC->ClothesColor = FLinearColor(0.35f, 0.33f, 0.3f);
			NPC->HatColor = MedievalColors::ClothBlue;
			NPC->bIsWoman = true;
			NPC->HairColor = FLinearColor(0.45f, 0.44f, 0.42f);
		});

	struct FVillagerDef { const TCHAR* Name; const TCHAR* PersonName; FLinearColor Clothes; FLinearColor Hat; bool bIsWoman = false; FLinearColor Hair = FLinearColor(0.10f, 0.05f, 0.025f); };
	const FVillagerDef Villagers[] = {
		{ TEXT("Tomas the Miller"), TEXT("Tomas"), MedievalColors::ClothBrown, MedievalColors::RoofThatch },
		{ TEXT("Ilsa the Weaver"),  TEXT("Ilsa"),  MedievalColors::ClothGreen, MedievalColors::ClothRed, true, FLinearColor(0.22f, 0.07f, 0.025f) },
		{ TEXT("Bren the Smith"),   TEXT("Bren"),  MedievalColors::StoneDark,  MedievalColors::Timber },
		{ TEXT("Old Hedda"),        TEXT("Hedda"), MedievalColors::ClothRed,   MedievalColors::Plaster, true, FLinearColor(0.4f, 0.39f, 0.37f) },
		{ TEXT("Young Pell"),       TEXT("Pell"),  MedievalColors::ClothBlue,  MedievalColors::Hay },
	};
	const TArray<FString> Gossip = {
		TEXT("Storms took the roof off the mill last spring. We are still patching it."),
		TEXT("Nobody has lived in the castle for years. The lord left after the storms and never came back."),
		TEXT("If you go into the woods, keep an eye out. People have dropped all sorts of things out there."),
		TEXT("They say there are old ruins to the south-east, older than the castle itself."),
		TEXT("The lake to the north is lovely at sunset. Cold, though."),
		TEXT("Elder Maren worries about the Sunstone. Says the harvest has not been the same without it."),
	};
	for (int32 i = 0; i < (int32)UE_ARRAY_COUNT(Villagers); ++i)
	{
		const float Angle = Rng.FRandRange(0.f, 360.f);
		const FVector2D Pos = VC + FVector2D(FMath::Cos(FMath::DegreesToRadians(Angle)), FMath::Sin(FMath::DegreesToRadians(Angle))) * Rng.FRandRange(600.f, 2000.f);
		const int32 NPCSeed = Rng.RandHelper(100000);
		SpawnGameplayActor<AMedievalNPC>(FVector(Pos.X, Pos.Y, VZ + NPCHalfHeight), FRotator(0.f, Angle, 0.f),
			[&, i, NPCSeed](AMedievalNPC* NPC)
			{
				NPC->NPCRole = ENPCRole::Villager;
				NPC->DisplayName = Villagers[i].Name;
				NPC->PersonName = Villagers[i].PersonName;
				NPC->ClothesColor = Villagers[i].Clothes;
				NPC->HatColor = Villagers[i].Hat;
				NPC->bIsWoman = Villagers[i].bIsWoman;
				NPC->HairColor = Villagers[i].Hair;
				NPC->bWanders = true;
				NPC->WanderCenter = Center;
				NPC->WanderRadius = 2600.f;
				NPC->RandomSeed = NPCSeed;
				for (int32 L = 0; L < 3; ++L)
				{
					NPC->Lines.Add(Gossip[(i + L * 2) % Gossip.Num()]);
				}
			});
	}

	SpawnChest(FVector(VC.X - 2000.f, VC.Y + 1300.f, VZ), RoadAngle, 15);
}

// ---------------------------------------------------------------------------------------------
// Castle
// ---------------------------------------------------------------------------------------------

void AMedievalWorldGenerator::AddTower(const FVector& G, float Radius, float Height, const FLinearColor& RoofColor)
{
	const float Base = G.Z - 200.f;
	AddShape(EMedievalShape::Cylinder, FVector(G.X, G.Y, Base + (Height + 200.f) * 0.5f), FVector(Radius * 2.f, Radius * 2.f, Height + 200.f),
		FQuat::Identity, MedievalColors::CastleStone);
	AddShape(EMedievalShape::Cylinder, FVector(G.X, G.Y, G.Z + Height + 30.f), FVector(Radius * 2.2f, Radius * 2.2f, 60.f),
		FQuat::Identity, MedievalColors::Stone);
	AddShape(EMedievalShape::Cone, FVector(G.X, G.Y, G.Z + Height + 60.f + Radius * 0.75f), FVector(Radius * 2.4f, Radius * 2.4f, Radius * 1.5f),
		FQuat::Identity, RoofColor);
}

void AMedievalWorldGenerator::AddMerlons(const FVector& Start, const FVector& End, float TopZ, const FVector& Outward, float WallThickness)
{
	const FVector Delta = FVector(End.X - Start.X, End.Y - Start.Y, 0.f);
	const float Length = (float)Delta.Size();
	const FVector Dir = Delta.GetSafeNormal();
	const FQuat Q = FRotationMatrix::MakeFromX(Dir).ToQuat();
	const int32 Count = FMath::FloorToInt(Length / 260.f);
	for (int32 i = 0; i < Count; ++i)
	{
		FVector P = Start + Dir * (i * 260.f + 130.f) + Outward * (WallThickness * 0.5f - 40.f);
		P.Z = TopZ + 60.f;
		AddBox(P, FVector(130.f, 80.f, 120.f), Q, MedievalColors::CastleStone);
	}
}

void AMedievalWorldGenerator::BuildCastle()
{
	const FVector2D C = CastleCenter();
	const float Z = CastleHeight();
	const float Hs = CastleHalfSize;
	const float T = CastleWallThickness;
	const float G = CastleGateWidth;
	const float Top = Z + CastleWallHeight;
	const float Base = Z - 200.f;
	const float WallZ = (Base + Top) * 0.5f;
	const float WallH = Top - Base;
	const FLinearColor Stone = MedievalColors::CastleStone;

	// Curtain walls. The west wall has the gate in its middle.
	AddBox(FVector(C.X, C.Y + Hs, WallZ), FVector(2.f * Hs + T, T, WallH), FQuat::Identity, Stone);
	AddBox(FVector(C.X, C.Y - Hs, WallZ), FVector(2.f * Hs + T, T, WallH), FQuat::Identity, Stone);
	AddBox(FVector(C.X + Hs, C.Y, WallZ), FVector(T, 2.f * Hs + T, WallH), FQuat::Identity, Stone);
	const float SegStart = G * 0.5f;
	const float SegEnd = Hs + T * 0.5f;
	for (float S : { -1.f, 1.f })
	{
		AddBox(FVector(C.X - Hs, C.Y + S * (SegStart + SegEnd) * 0.5f, WallZ), FVector(T, SegEnd - SegStart, WallH), FQuat::Identity, Stone);
	}
	const float LintelBottom = Z + CastleGateHeight;
	AddBox(FVector(C.X - Hs, C.Y, (LintelBottom + Top) * 0.5f), FVector(T, G + 20.f, Top - LintelBottom), FQuat::Identity, Stone);

	// Battlements.
	const FVector NW(C.X + Hs, C.Y - Hs, 0), NE(C.X + Hs, C.Y + Hs, 0), SW(C.X - Hs, C.Y - Hs, 0), SE(C.X - Hs, C.Y + Hs, 0);
	AddMerlons(SE, NE, Top, FVector(0, 1, 0), T);
	AddMerlons(SW, NW, Top, FVector(0, -1, 0), T);
	AddMerlons(NW, NE, Top, FVector(1, 0, 0), T);
	AddMerlons(SW, SE, Top, FVector(-1, 0, 0), T);

	// Corner towers and the gatehouse towers.
	for (float SX : { -1.f, 1.f })
	{
		for (float SY : { -1.f, 1.f })
		{
			AddTower(FVector(C.X + SX * Hs, C.Y + SY * Hs, Z), 520.f, 1600.f, MedievalColors::RoofSlate);
		}
		AddTower(FVector(C.X - Hs - 50.f, C.Y + SX * (G * 0.5f + 380.f), Z), 360.f, 1350.f, MedievalColors::RoofRed);
	}

	// The keep, towards the back (east) of the courtyard.
	const FVector Keep(C.X + 900.f, C.Y, Z);
	const float KeepHalf = 950.f;
	const float KeepTop = Z + 2400.f;
	AddBox(FVector(Keep.X, Keep.Y, (Base + KeepTop) * 0.5f), FVector(KeepHalf * 2.f, KeepHalf * 2.f, KeepTop - Base), FQuat::Identity, Stone);
	const FVector KNW(Keep.X + KeepHalf, Keep.Y - KeepHalf, 0), KNE(Keep.X + KeepHalf, Keep.Y + KeepHalf, 0);
	const FVector KSW(Keep.X - KeepHalf, Keep.Y - KeepHalf, 0), KSE(Keep.X - KeepHalf, Keep.Y + KeepHalf, 0);
	AddMerlons(KSE, KNE, KeepTop, FVector(0, 1, 0), 160.f);
	AddMerlons(KSW, KNW, KeepTop, FVector(0, -1, 0), 160.f);
	AddMerlons(KNW, KNE, KeepTop, FVector(1, 0, 0), 160.f);
	AddMerlons(KSW, KSE, KeepTop, FVector(-1, 0, 0), 160.f);
	for (float SX : { -1.f, 1.f })
	{
		for (float SY : { -1.f, 1.f })
		{
			AddTower(FVector(Keep.X + SX * KeepHalf, Keep.Y + SY * KeepHalf, Z), 220.f, 2900.f, MedievalColors::RoofSlate);
		}
	}
	AddBox(FVector(Keep.X - KeepHalf - 6.f, Keep.Y, Z + 160.f), FVector(14.f, 200.f, 320.f), FQuat::Identity, MedievalColors::Door, false);
	for (float SY : { -1.f, 1.f })
	{
		AddBox(FVector(Keep.X - KeepHalf - 6.f, Keep.Y + SY * 500.f, Z + 1500.f), FVector(14.f, 70.f, 160.f), FQuat::Identity, MedievalColors::Window, false);
	}

	// Flag on the keep.
	AddShape(EMedievalShape::Cylinder, FVector(Keep.X, Keep.Y, KeepTop + 300.f), FVector(14.f, 14.f, 600.f), FQuat::Identity, MedievalColors::Timber, false);
	AddBox(FVector(Keep.X, Keep.Y + 70.f, KeepTop + 520.f), FVector(6.f, 130.f, 80.f), FQuat::Identity, MedievalColors::Banner, false);

	// Courtyard props.
	for (int32 i = 0; i < 4; ++i)
	{
		AddShape(EMedievalShape::Cylinder, FVector(C.X - 2400.f + i * 90.f, C.Y - 2500.f, Z + 55.f), FVector(80.f, 80.f, 110.f), FQuat::Identity, MedievalColors::Timber);
	}
	AddBox(FVector(C.X + 2400.f, C.Y - 2400.f, Z + 50.f), FVector(100.f, 100.f, 100.f), YawQuat(20.f), MedievalColors::Timber);
	AddBox(FVector(C.X + 2400.f, C.Y - 2250.f, Z + 40.f), FVector(80.f, 80.f, 80.f), YawQuat(-10.f), MedievalColors::Timber);

	// The relic on its pedestal in front of the keep.
	const FVector Pedestal(C.X - 450.f, C.Y, Z);
	AddBox(Pedestal + FVector(0, 0, 50.f), FVector(90.f, 90.f, 100.f), FQuat::Identity, MedievalColors::Stone);
	AddBox(Pedestal + FVector(0, 0, 5.f), FVector(200.f, 200.f, 30.f), FQuat::Identity, MedievalColors::StoneDark);
	SpawnGameplayActor<ARelicPickup>(Pedestal + FVector(0, 0, 165.f), FRotator::ZeroRotator, [](ARelicPickup*) {});

	SpawnChest(FVector(C.X - 2300.f, C.Y + 2300.f, Z), -45.f, 120);

	// Gate, lever and guard.
	ACastleGate* Gate = SpawnGameplayActor<ACastleGate>(FVector(C.X - Hs, C.Y, Z), FRotator::ZeroRotator, [](ACastleGate*) {});
	SpawnGameplayActor<AGateLever>(FVector(C.X - Hs - T * 0.5f - 12.f, C.Y + G * 0.5f + 380.f + 360.f + 200.f, Z + 130.f), FRotator::ZeroRotator,
		[Gate](AGateLever* Lever) { Lever->Gate = Gate; });

	SpawnGameplayActor<AMedievalNPC>(FVector(C.X - Hs - 500.f, C.Y - G * 0.5f - 250.f, GetHeight(C.X - Hs - 500.f, C.Y - G * 0.5f - 250.f) + NPCHalfHeight),
		FRotator(0.f, 180.f, 0.f),
		[](AMedievalNPC* NPC)
		{
			NPC->NPCRole = ENPCRole::Guard;
			NPC->DisplayName = TEXT("Guard Aldric");
			NPC->PersonName = TEXT("Aldric");
			NPC->ClothesColor = MedievalColors::Banner;
			NPC->Lines = {
				TEXT("Halt! Ah, you're here for the Sunstone? Elder Maren sent word."),
				TEXT("The gate lever is on the wall, to the right of the gatehouse as you face it."),
				TEXT("I've guarded an empty castle for three winters now. Don't tell anyone, but I talk to the crows."),
			};
		});
}

// ---------------------------------------------------------------------------------------------
// Ruins
// ---------------------------------------------------------------------------------------------

void AMedievalWorldGenerator::BuildRuins(FRandomStream& Rng)
{
	const FVector2D RC = RuinsCenter();
	const float Z = RuinsHeight();
	const float Radius = 700.f;
	const int32 Blocks = 16;
	for (int32 i = 0; i < Blocks; ++i)
	{
		if (i == 0 || i == 1)
		{
			continue; // the doorway
		}
		const float Angle = i * (360.f / Blocks);
		const FVector2D P = RC + FVector2D(FMath::Cos(FMath::DegreesToRadians(Angle)), FMath::Sin(FMath::DegreesToRadians(Angle))) * Radius;
		const float H = Rng.FRandRange(150.f, 1100.f);
		AddBox(FVector(P.X, P.Y, Z - 100.f + H * 0.5f), FVector(160.f, 290.f, H + 100.f), YawQuat(Angle), MedievalColors::StoneDark);
	}
	for (int32 i = 0; i < 10; ++i)
	{
		const float Angle = Rng.FRandRange(0.f, 360.f);
		const FVector2D P = RC + FVector2D(FMath::Cos(FMath::DegreesToRadians(Angle)), FMath::Sin(FMath::DegreesToRadians(Angle))) * Rng.FRandRange(1100.f, 2000.f);
		const FVector Size(Rng.FRandRange(80.f, 200.f), Rng.FRandRange(80.f, 250.f), Rng.FRandRange(60.f, 140.f));
		AddBox(FVector(P.X, P.Y, GetHeight(P.X, P.Y) + Size.Z * 0.3f), Size, FQuat(FRotator(Rng.FRandRange(-15.f, 15.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-15.f, 15.f))), MedievalColors::StoneDark);
	}
	SpawnChest(FVector(RC.X, RC.Y, Z), 0.f, 80);
}

// ---------------------------------------------------------------------------------------------
// Nature
// ---------------------------------------------------------------------------------------------

void AMedievalWorldGenerator::ScatterNature(FRandomStream& Rng)
{
	const FVector2D VC = VillageCenter();
	const FVector2D CC = CastleCenter();
	const FVector2D RC = RuinsCenter();
	const float Range = HalfSize * 0.92f;

	auto IsClear = [&](float X, float Y, float VillageClear, float CastleClear, float RoadClear)
	{
		const FVector2D P(X, Y);
		return FVector2D::Distance(P, VC) > VillageClear
			&& FVector2D::Distance(P, CC) > CastleClear
			&& FVector2D::Distance(P, RC) > 2600.f
			&& DistanceToRoad(X, Y) > RoadClear;
	};

	// Trees cluster into forests by following a noise mask.
	int32 Placed = 0;
	for (int32 Attempt = 0; Attempt < TreeCount * 15 && Placed < TreeCount; ++Attempt)
	{
		const float X = Rng.FRandRange(-Range, Range);
		const float Y = Rng.FRandRange(-Range, Range);
		if (FMath::PerlinNoise2D(FVector2D(X / 22000.f + 11.f, Y / 22000.f - 4.f)) < -0.05f)
		{
			continue;
		}
		if (!IsClear(X, Y, 16000.f, 10500.f, 900.f))
		{
			continue;
		}
		const float Z = GetHeight(X, Y);
		if (Z < WaterLevel + 200.f || Z > 9000.f || GetNormal(X, Y).Z < 0.83f)
		{
			continue;
		}

		const float S = Rng.FRandRange(0.8f, 1.5f);
		const FQuat Yaw = YawQuat(Rng.FRandRange(0.f, 360.f));
		if (Rng.FRand() < 0.65f)
		{
			const FLinearColor Needles = Rng.FRand() < 0.5f ? MedievalColors::Pine : MedievalColors::PineAlt;
			AddShape(EMedievalShape::Cylinder, FVector(X, Y, Z + 150.f * S - 20.f), FVector(40.f * S, 40.f * S, 300.f * S), FQuat::Identity, MedievalColors::Trunk);
			AddShape(EMedievalShape::Cone, FVector(X, Y, Z + 550.f * S), FVector(380.f * S, 380.f * S, 520.f * S), Yaw, Needles, false);
			AddShape(EMedievalShape::Cone, FVector(X, Y, Z + 900.f * S), FVector(270.f * S, 270.f * S, 380.f * S), Yaw, Needles, false);
		}
		else
		{
			const FLinearColor Leaves = Rng.FRand() < 0.5f ? MedievalColors::Leaf : MedievalColors::LeafAlt;
			AddShape(EMedievalShape::Cylinder, FVector(X, Y, Z + 190.f * S - 20.f), FVector(50.f * S, 50.f * S, 380.f * S), FQuat::Identity, MedievalColors::Trunk);
			AddShape(EMedievalShape::Sphere, FVector(X, Y, Z + 560.f * S), FVector(480.f * S, 480.f * S, 420.f * S), Yaw, Leaves, false);
		}
		++Placed;
	}

	// Bushes anywhere green.
	Placed = 0;
	for (int32 Attempt = 0; Attempt < BushCount * 6 && Placed < BushCount; ++Attempt)
	{
		const float X = Rng.FRandRange(-Range, Range);
		const float Y = Rng.FRandRange(-Range, Range);
		if (!IsClear(X, Y, 9500.f, 6000.f, 600.f))
		{
			continue;
		}
		const float Z = GetHeight(X, Y);
		if (Z < WaterLevel + 150.f || Z > 9000.f || GetNormal(X, Y).Z < 0.8f)
		{
			continue;
		}
		const float S = Rng.FRandRange(120.f, 230.f);
		AddShape(EMedievalShape::Sphere, FVector(X, Y, Z + S * 0.25f), FVector(S, S * Rng.FRandRange(0.8f, 1.2f), S * 0.7f), YawQuat(Rng.FRandRange(0.f, 360.f)), MedievalColors::Bush, false);
		++Placed;
	}

	// Rocks, including on slopes and in the mountains.
	Placed = 0;
	for (int32 Attempt = 0; Attempt < RockCount * 6 && Placed < RockCount; ++Attempt)
	{
		const float X = Rng.FRandRange(-Range, Range);
		const float Y = Rng.FRandRange(-Range, Range);
		if (!IsClear(X, Y, 10000.f, 7000.f, 700.f))
		{
			continue;
		}
		const float Z = GetHeight(X, Y);
		if (Z < WaterLevel - 300.f || GetNormal(X, Y).Z < 0.5f)
		{
			continue;
		}
		const FVector Size(Rng.FRandRange(150.f, 600.f), Rng.FRandRange(150.f, 600.f), Rng.FRandRange(100.f, 350.f));
		const FQuat Rot(FRotator(Rng.FRandRange(-20.f, 20.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-20.f, 20.f)));
		AddShape(EMedievalShape::Sphere, FVector(X, Y, Z + Size.Z * 0.15f), Size, Rot, Rng.FRand() < 0.5f ? MedievalColors::Rock : MedievalColors::Stone);
		++Placed;
	}
}

void AMedievalWorldGenerator::SpawnWildChests(FRandomStream& Rng)
{
	const FVector2D VC = VillageCenter();
	const FVector2D CC = CastleCenter();
	const float Range = HalfSize * 0.8f;
	int32 Placed = 0;
	for (int32 Attempt = 0; Attempt < 2000 && Placed < 5; ++Attempt)
	{
		const float X = Rng.FRandRange(-Range, Range);
		const float Y = Rng.FRandRange(-Range, Range);
		const FVector2D P(X, Y);
		if (FVector2D::Distance(P, VC) < 20000.f || FVector2D::Distance(P, CC) < 12000.f || DistanceToRoad(X, Y) < 3000.f)
		{
			continue;
		}
		const float Z = GetHeight(X, Y);
		if (Z < WaterLevel + 200.f || Z > 8000.f || GetNormal(X, Y).Z < 0.9f)
		{
			continue;
		}
		SpawnChest(FVector(X, Y, Z), Rng.FRandRange(0.f, 360.f), Rng.RandRange(20, 60));
		// A stone marker so chests can be spotted from a distance.
		AddShape(EMedievalShape::Cylinder, FVector(X + 150.f, Y, Z + 120.f), FVector(50.f, 50.f, 300.f), FQuat::Identity, MedievalColors::StoneDark);
		AddShape(EMedievalShape::Sphere, FVector(X + 150.f, Y, Z + 290.f), FVector(60.f, 60.f, 60.f), FQuat::Identity, MedievalColors::Gold, false);
		++Placed;
	}
}

void AMedievalWorldGenerator::SpawnPlayerStart()
{
	const FVector2D VC = VillageCenter();
	const FVector2D Start = VC + FVector2D(1300.f, 1000.f);
	const FVector2D Elder = VC + FVector2D(350.f, 250.f);
	const FVector Location(Start.X, Start.Y, VillageHeight() + 120.f);

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	PlayerStart = GetWorld()->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), Location, FRotator(0.f, YawTowards(Start, Elder), 0.f), Params);
}
