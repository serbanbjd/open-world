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
	return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
}

UMaterialInstanceDynamic* MedievalAssets::MakeColorMaterial(UObject* Outer, const FLinearColor& Color)
{
	UMaterialInterface* Base = GetBaseMaterial();
	if (!Base)
	{
		return nullptr;
	}
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, Outer);
	MID->SetVectorParameterValue(TEXT("Color"), Color);
	return MID;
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
