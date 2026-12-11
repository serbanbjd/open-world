#pragma once

#include "CoreMinimal.h"

class UStaticMesh;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/** The engine's built-in basic shapes. All are 100 cm in size and centred on their pivot (the plane is flat at Z=0). */
enum class EMedievalShape : uint8
{
	Cube,
	Cylinder,
	Cone,
	Sphere,
	Plane
};

namespace MedievalAssets
{
	MEDIEVALPOC_API UStaticMesh* GetShape(EMedievalShape Shape);
	/**
	 * The project's master surface material (/Game/Materials/M_MedievalSurface, made by Tools/make_materials.py):
	 * a colour broken up by world-space noise, with varied roughness. Falls back to the engine's flat BasicShapeMaterial.
	 */
	MEDIEVALPOC_API UMaterialInterface* GetBaseMaterial();

	/** How a surface reacts to light, on top of its colour. */
	struct FSurfaceLook
	{
		float Roughness = 0.8f;
		/** How much the noise brightens/darkens the colour, 0-1. */
		float Variation = 0.2f;
		float Metallic = 0.f;
		/** Below 1 gives larger patches (terrain), above 1 finer grain. */
		float NoiseScale = 1.f;
	};

	/** The look that suits a palette colour: wet water, polished gold, rough stone, patchy grass... */
	MEDIEVALPOC_API FSurfaceLook LookForColor(const FLinearColor& Color);

	MEDIEVALPOC_API UMaterialInstanceDynamic* MakeSurfaceMaterial(UObject* Outer, const FLinearColor& Color, const FSurfaceLook& Look);

	/** A material for a palette colour, with the look from LookForColor. */
	MEDIEVALPOC_API UMaterialInstanceDynamic* MakeColorMaterial(UObject* Outer, const FLinearColor& Color);

	/** Give a mesh component a basic shape and a flat colour. Call it from OnConstruction or later, not from a constructor. */
	MEDIEVALPOC_API void Dress(UStaticMeshComponent* Comp, EMedievalShape Shape, const FLinearColor& Color, bool bCollision = false);
}

/** One palette for the whole blockout, so the world reads as one style. Values are linear colour. */
namespace MedievalColors
{
	inline const FLinearColor Grass(0.10f, 0.22f, 0.045f);
	inline const FLinearColor Dirt(0.20f, 0.13f, 0.06f);
	inline const FLinearColor Sand(0.50f, 0.43f, 0.27f);
	inline const FLinearColor Rock(0.20f, 0.19f, 0.18f);
	inline const FLinearColor Snow(0.85f, 0.87f, 0.90f);
	inline const FLinearColor Water(0.02f, 0.07f, 0.12f);

	inline const FLinearColor Plaster(0.65f, 0.58f, 0.45f);
	inline const FLinearColor PlasterWarm(0.60f, 0.47f, 0.32f);
	inline const FLinearColor Timber(0.13f, 0.07f, 0.03f);
	inline const FLinearColor Door(0.09f, 0.05f, 0.02f);
	inline const FLinearColor Window(0.02f, 0.025f, 0.035f);
	inline const FLinearColor RoofThatch(0.38f, 0.29f, 0.12f);
	inline const FLinearColor RoofRed(0.33f, 0.09f, 0.05f);
	inline const FLinearColor RoofSlate(0.12f, 0.13f, 0.16f);

	inline const FLinearColor Stone(0.33f, 0.32f, 0.30f);
	inline const FLinearColor StoneDark(0.20f, 0.20f, 0.19f);
	inline const FLinearColor CastleStone(0.42f, 0.40f, 0.36f);

	inline const FLinearColor Trunk(0.11f, 0.065f, 0.03f);
	inline const FLinearColor Pine(0.02f, 0.09f, 0.03f);
	inline const FLinearColor PineAlt(0.03f, 0.11f, 0.025f);
	inline const FLinearColor Leaf(0.07f, 0.18f, 0.03f);
	inline const FLinearColor LeafAlt(0.12f, 0.20f, 0.03f);
	inline const FLinearColor Bush(0.05f, 0.14f, 0.03f);
	inline const FLinearColor Hay(0.55f, 0.45f, 0.15f);

	inline const FLinearColor Gold(1.0f, 0.70f, 0.15f);
	inline const FLinearColor Iron(0.25f, 0.25f, 0.27f);
	inline const FLinearColor Banner(0.50f, 0.05f, 0.05f);
	inline const FLinearColor ClothBlue(0.08f, 0.15f, 0.45f);
	inline const FLinearColor ClothGreen(0.12f, 0.30f, 0.10f);
	inline const FLinearColor ClothRed(0.50f, 0.10f, 0.08f);
	inline const FLinearColor ClothBrown(0.30f, 0.18f, 0.09f);
	inline const FLinearColor Skin(0.80f, 0.55f, 0.40f);
}
