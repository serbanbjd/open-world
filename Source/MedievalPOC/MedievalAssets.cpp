#include "MedievalAssets.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

UStaticMesh* MedievalAssets::GetShape(EMedievalShape Shape)
{
	const TCHAR* Path = TEXT("/Engine/BasicShapes/Cube.Cube");
	switch (Shape)
	{
	case EMedievalShape::Cube:     Path = TEXT("/Engine/BasicShapes/Cube.Cube"); break;
	case EMedievalShape::Cylinder: Path = TEXT("/Engine/BasicShapes/Cylinder.Cylinder"); break;
	case EMedievalShape::Cone:     Path = TEXT("/Engine/BasicShapes/Cone.Cone"); break;
	case EMedievalShape::Sphere:   Path = TEXT("/Engine/BasicShapes/Sphere.Sphere"); break;
	case EMedievalShape::Plane:    Path = TEXT("/Engine/BasicShapes/Plane.Plane"); break;
	}
	return LoadObject<UStaticMesh>(nullptr, Path);
}

UMaterialInterface* MedievalAssets::GetBaseMaterial()
{
	static TWeakObjectPtr<UMaterialInterface> CachedSurfaceMaterial;
	if (UMaterialInterface* Cached = CachedSurfaceMaterial.Get())
	{
		return Cached;
	}
	UMaterialInterface* SurfaceMaterial = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Materials/M_MedievalSurface.M_MedievalSurface"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!SurfaceMaterial)
	{
		SurfaceMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
	CachedSurfaceMaterial = SurfaceMaterial;
	return SurfaceMaterial;
}

MedievalAssets::FSurfaceLook MedievalAssets::LookForColor(const FLinearColor& Color)
{
	using namespace MedievalColors;
	auto Look = [](float Roughness, float Variation, float Metallic = 0.f, float NoiseScale = 1.f)
	{
		FSurfaceLook Result;
		Result.Roughness = Roughness;
		Result.Variation = Variation;
		Result.Metallic = Metallic;
		Result.NoiseScale = NoiseScale;
		return Result;
	};

	// Ground: big soft patches so the terrain does not read as one flat colour.
	if (Color.Equals(Grass))  return Look(0.9f, 0.6f, 0.f, 1.5f);
	if (Color.Equals(Dirt))   return Look(0.95f, 0.4f, 0.f, 1.2f);
	if (Color.Equals(Sand))   return Look(0.9f, 0.2f, 0.f, 0.8f);
	if (Color.Equals(Rock))   return Look(0.8f, 0.4f, 0.f, 0.7f);
	if (Color.Equals(Snow))   return Look(0.55f, 0.08f, 0.f, 0.5f);
	if (Color.Equals(Water))  return Look(0.04f, 0.1f, 0.f, 0.3f);

	// Building materials.
	if (Color.Equals(Plaster) || Color.Equals(PlasterWarm)) return Look(0.9f, 0.18f, 0.f, 1.5f);
	if (Color.Equals(Stone) || Color.Equals(StoneDark) || Color.Equals(CastleStone)) return Look(0.85f, 0.35f, 0.f, 1.2f);
	if (Color.Equals(Timber) || Color.Equals(Door) || Color.Equals(Trunk)) return Look(0.75f, 0.3f, 0.f, 2.5f);
	if (Color.Equals(Window)) return Look(0.1f, 0.05f);
	if (Color.Equals(RoofThatch) || Color.Equals(Hay)) return Look(0.95f, 0.4f, 0.f, 3.f);
	if (Color.Equals(RoofRed) || Color.Equals(RoofSlate)) return Look(0.7f, 0.25f, 0.f, 2.f);

	// Metals.
	if (Color.Equals(Gold)) return Look(0.25f, 0.1f, 1.f, 3.f);
	if (Color.Equals(Iron)) return Look(0.45f, 0.2f, 1.f, 3.f);

	// Foliage and cloth.
	if (Color.Equals(Pine) || Color.Equals(PineAlt) || Color.Equals(Leaf) || Color.Equals(LeafAlt) || Color.Equals(Bush))
	{
		return Look(0.8f, 0.35f, 0.f, 3.f);
	}
	return Look(0.8f, 0.2f, 0.f, 2.f);
}

UMaterialInstanceDynamic* MedievalAssets::MakeSurfaceMaterial(UObject* Outer, const FLinearColor& Color, const FSurfaceLook& Look)
{
	UMaterialInterface* Base = GetBaseMaterial();
	if (!Base)
	{
		return nullptr;
	}
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, Outer);
	MID->SetVectorParameterValue(TEXT("Color"), Color);
	MID->SetScalarParameterValue(TEXT("Roughness"), Look.Roughness);
	MID->SetScalarParameterValue(TEXT("Variation"), Look.Variation);
	MID->SetScalarParameterValue(TEXT("Metallic"), Look.Metallic);
	MID->SetScalarParameterValue(TEXT("NoiseScale"), Look.NoiseScale);
	return MID;
}

UMaterialInstanceDynamic* MedievalAssets::MakeColorMaterial(UObject* Outer, const FLinearColor& Color)
{
	return MakeSurfaceMaterial(Outer, Color, LookForColor(Color));
}

void MedievalAssets::Dress(UStaticMeshComponent* Comp, EMedievalShape Shape, const FLinearColor& Color, bool bCollision)
{
	if (!Comp)
	{
		return;
	}
	Comp->SetStaticMesh(GetShape(Shape));
	Comp->SetMaterial(0, MakeColorMaterial(Comp, Color));
	if (bCollision)
	{
		Comp->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
	else
	{
		Comp->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	}
}
