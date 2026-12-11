"""Builds the project's master surface material.

Run once from the editor (Tools > Execute Python Script) or headless:
  UnrealEditor-Cmd MedievalPOC.uproject -run=pythonscript -script=Tools/make_materials.py
It writes /Game/Materials/M_MedievalSurface. The C++ code loads it and makes one
instance per colour; if it is missing the game falls back to the engine's flat material.

The material needs no textures: two layers of 3D noise in world space break up
flat colours with large patches and fine grain, and vary the roughness, so stone,
plaster, timber and grass stop looking like plastic.
"""
import unreal

material_folder = "/Game/Materials"
material_name = "M_MedievalSurface"
material_path = f"{material_folder}/{material_name}"

editing_library = unreal.MaterialEditingLibrary
asset_library = unreal.EditorAssetLibrary

if asset_library.does_asset_exist(material_path):
    asset_library.delete_asset(material_path)

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
material = asset_tools.create_asset(material_name, material_folder, unreal.Material, unreal.MaterialFactoryNew())
material.set_editor_property("used_with_instanced_static_meshes", True)


def add_node(expression_class, x, y, **properties):
    node = editing_library.create_material_expression(material, expression_class, x, y)
    for property_name, property_value in properties.items():
        node.set_editor_property(property_name, property_value)
    return node


def connect(from_node, to_node, to_pin, from_pin=""):
    editing_library.connect_material_expressions(from_node, from_pin, to_node, to_pin)


def scalar_parameter(name, default_value, x, y):
    return add_node(unreal.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=default_value)


noise_function = getattr(unreal.NoiseFunction, "NOISEFUNCTION_GRADIENT_TEX3D", None) or unreal.NoiseFunction.NOISEFUNCTION_SIMPLEX_TEX

# Parameters
color_parameter = add_node(unreal.MaterialExpressionVectorParameter, -900, -300,
                           parameter_name="Color", default_value=unreal.LinearColor(0.5, 0.5, 0.5, 1.0))
variation_parameter = scalar_parameter("Variation", 0.25, -900, -100)
roughness_parameter = scalar_parameter("Roughness", 0.85, -900, 300)
metallic_parameter = scalar_parameter("Metallic", 0.0, -900, 500)
noise_scale_parameter = scalar_parameter("NoiseScale", 1.0, -1500, 100)

# World position, scaled so big objects (terrain) can use larger patches.
world_position = add_node(unreal.MaterialExpressionWorldPosition, -1500, -50)
scaled_position = add_node(unreal.MaterialExpressionMultiply, -1300, 0)
connect(world_position, scaled_position, "A")
connect(noise_scale_parameter, scaled_position, "B")

# Large patches (a few metres) and fine grain (tens of cm).
macro_noise = add_node(unreal.MaterialExpressionNoise, -1100, -100, scale=0.0025, levels=3,
                       noise_function=noise_function, output_min=0.0, output_max=1.0, turbulence=False)
micro_noise = add_node(unreal.MaterialExpressionNoise, -1100, 150, scale=0.04, levels=2,
                       noise_function=noise_function, output_min=0.0, output_max=1.0, turbulence=True)
connect(scaled_position, macro_noise, "Position")
connect(scaled_position, micro_noise, "Position")

mixed_noise = add_node(unreal.MaterialExpressionLinearInterpolate, -800, 50, const_alpha=0.35)
connect(macro_noise, mixed_noise, "A")
connect(micro_noise, mixed_noise, "B")

# Brightness factor between (1 - Variation) and (1 + Variation).
darkest_factor = add_node(unreal.MaterialExpressionOneMinus, -650, -150)
connect(variation_parameter, darkest_factor, "Input")
brightest_factor = add_node(unreal.MaterialExpressionAdd, -650, -50, const_a=1.0)
connect(variation_parameter, brightest_factor, "B")
brightness_factor = add_node(unreal.MaterialExpressionLinearInterpolate, -450, -100)
connect(darkest_factor, brightness_factor, "A")
connect(brightest_factor, brightness_factor, "B")
connect(mixed_noise, brightness_factor, "Alpha")

base_color = add_node(unreal.MaterialExpressionMultiply, -250, -250)
connect(color_parameter, base_color, "A")
connect(brightness_factor, base_color, "B")
editing_library.connect_material_property(base_color, "", unreal.MaterialProperty.MP_BASE_COLOR)

# Roughness wanders +-0.12 around the parameter with the fine grain.
roughness_low = add_node(unreal.MaterialExpressionSubtract, -650, 300, const_b=0.12)
connect(roughness_parameter, roughness_low, "A")
roughness_high = add_node(unreal.MaterialExpressionAdd, -650, 400, const_b=0.12)
connect(roughness_parameter, roughness_high, "A")
roughness = add_node(unreal.MaterialExpressionLinearInterpolate, -450, 350)
connect(roughness_low, roughness, "A")
connect(roughness_high, roughness, "B")
connect(micro_noise, roughness, "Alpha")
editing_library.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)

editing_library.connect_material_property(metallic_parameter, "", unreal.MaterialProperty.MP_METALLIC)

editing_library.layout_material_expressions(material)
editing_library.recompile_material(material)
asset_library.save_asset(material_path, only_if_is_dirty=False)
unreal.log(f"Saved {material_path}")
