"""Builds the material that recolours the imported characters' modern clothes.

Run it like make_materials.py. It writes /Game/Materials/M_MedievalCloth, which the game fills in at runtime
with each garment's own textures, so it contains none of the sample's assets.

Strongly coloured parts of a garment take DyeColor. White, grey and black parts take PlainColor. Both keep the
folds and seams that are painted into the original texture.
"""
import unreal

material_folder = "/Game/Materials"
material_name = "M_MedievalCloth"
material_path = f"{material_folder}/{material_name}"

editing_library = unreal.MaterialEditingLibrary
asset_library = unreal.EditorAssetLibrary

if asset_library.does_asset_exist(material_path):
    asset_library.delete_asset(material_path)

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
material = asset_tools.create_asset(material_name, material_folder, unreal.Material, unreal.MaterialFactoryNew())
material.set_editor_property("used_with_skeletal_mesh", True)
material.set_editor_property("used_with_clothing", True)


def add_node(expression_class, x, y, **properties):
    node = editing_library.create_material_expression(material, expression_class, x, y)
    for property_name, property_value in properties.items():
        node.set_editor_property(property_name, property_value)
    return node


def connect(from_node, to_node, to_pin, from_pin=""):
    if not editing_library.connect_material_expressions(from_node, from_pin, to_node, to_pin):
        raise RuntimeError(f"Could not connect {from_node.get_name()} to {to_node.get_name()}.{to_pin}")


def vector_parameter(name, color, x, y):
    return add_node(unreal.MaterialExpressionVectorParameter, x, y, parameter_name=name,
                    default_value=unreal.LinearColor(*color, 1.0))


def scalar_parameter(name, default_value, x, y):
    return add_node(unreal.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=default_value)


garment_texture = add_node(unreal.MaterialExpressionTextureSampleParameter2D, -1500, -200,
                           parameter_name="GarmentColor",
                           texture=unreal.load_asset("/Engine/EngineResources/DefaultTexture"))
garment_normal = add_node(unreal.MaterialExpressionTextureSampleParameter2D, -1500, 400,
                          parameter_name="GarmentNormal",
                          texture=unreal.load_asset("/Engine/EngineMaterials/DefaultNormal"),
                          sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)

def custom_input(name):
    node_input = unreal.CustomInput()
    node_input.set_editor_property("input_name", name)
    return node_input


# 0 where the texture is grey, 1 where it is strongly coloured.
saturation = add_node(unreal.MaterialExpressionCustom, -1100, -300,
                      code="float highest = max(Color.r, max(Color.g, Color.b));\n"
                           "float lowest = min(Color.r, min(Color.g, Color.b));\n"
                           "return max(smoothstep(0.25, 0.6, (highest - lowest) / max(highest, 0.001)), DyeEverything);",
                      output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1,
                      inputs=[custom_input("Color"), custom_input("DyeEverything")])
connect(garment_texture, saturation, "Color", "RGB")
connect(scalar_parameter("DyeEverything", 0.0, -1500, 50), saturation, "DyeEverything")

grey_detail = add_node(unreal.MaterialExpressionDesaturation, -1100, -100)
connect(garment_texture, grey_detail, "", "RGB")

dyed = add_node(unreal.MaterialExpressionMultiply, -700, -300)
dyed_detail = add_node(unreal.MaterialExpressionMultiply, -900, -300)
connect(grey_detail, dyed_detail, "A")
connect(scalar_parameter("DyeBrightness", 3.0, -1100, 50), dyed_detail, "B")
connect(dyed_detail, dyed, "A")
connect(vector_parameter("DyeColor", (0.3, 0.18, 0.09), -900, -450), dyed, "B")

plain = add_node(unreal.MaterialExpressionMultiply, -700, 0)
connect(grey_detail, plain, "A")
connect(vector_parameter("PlainColor", (0.6, 0.52, 0.4), -900, 100), plain, "B")

base_color = add_node(unreal.MaterialExpressionLinearInterpolate, -400, -150)
connect(plain, base_color, "A")
connect(dyed, base_color, "B")
connect(saturation, base_color, "Alpha")

editing_library.connect_material_property(base_color, "", unreal.MaterialProperty.MP_BASE_COLOR)
editing_library.connect_material_property(garment_normal, "RGB", unreal.MaterialProperty.MP_NORMAL)
editing_library.connect_material_property(scalar_parameter("Roughness", 0.9, -400, 200), "", unreal.MaterialProperty.MP_ROUGHNESS)

editing_library.layout_material_expressions(material)
editing_library.recompile_material(material)
asset_library.save_asset(material_path, only_if_is_dirty=False)
unreal.log(f"Saved {material_path}")
