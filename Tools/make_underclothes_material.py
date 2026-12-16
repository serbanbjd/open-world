"""Builds the material for the MetaHumans' sleeves, trousers and shoes.

Run it like make_materials.py. MetaHuman's free outfit is a T-shirt and shorts. The game draws the body mesh a second
time, slightly larger, with this material. It shows linen on the arms, cloth on the legs and leather on the feet, and
hides everything else. The joint positions come from each body's rest pose, so it fits any height and build.
"""
import unreal

material_folder = "/Game/Materials"
material_name = "M_MedievalUnderclothes"
material_path = f"{material_folder}/{material_name}"

editing_library = unreal.MaterialEditingLibrary
asset_library = unreal.EditorAssetLibrary

if asset_library.does_asset_exist(material_path):
    asset_library.delete_asset(material_path)

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
material = asset_tools.create_asset(material_name, material_folder, unreal.Material, unreal.MaterialFactoryNew())
material.set_editor_property("used_with_skeletal_mesh", True)
material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)


def add_node(expression_class, x, y, **properties):
    node = editing_library.create_material_expression(material, expression_class, x, y)
    for property_name, property_value in properties.items():
        node.set_editor_property(property_name, property_value)
    return node


def connect(from_node, to_node, to_pin, from_pin=""):
    if not editing_library.connect_material_expressions(from_node, from_pin, to_node, to_pin):
        raise RuntimeError(f"Could not connect {from_node.get_name()} to {to_node.get_name()}.{to_pin}")


def custom_node(code, output_type, inputs, x, y):
    """inputs maps each input's name to (node, output pin)."""
    custom_inputs = []
    for input_name in inputs:
        custom_input = unreal.CustomInput()
        custom_input.set_editor_property("input_name", input_name)
        custom_inputs.append(custom_input)
    node = add_node(unreal.MaterialExpressionCustom, x, y, code=code, output_type=output_type, inputs=custom_inputs)
    for input_name, (from_node, from_pin) in inputs.items():
        connect(from_node, node, input_name, from_pin)
    return node


def vector_parameter(name, value, x, y):
    return add_node(unreal.MaterialExpressionVectorParameter, x, y, parameter_name=name,
                    default_value=unreal.LinearColor(*value, 1.0))


# Rest-pose joints of the left side, in cm. The right side is its mirror image.
joints = {
    "UpperArm": vector_parameter("UpperArm", (17.0, 0.0, 145.0), -1800, 0),
    "Hand": vector_parameter("Hand", (52.0, 0.0, 100.0), -1800, 200),
    "Thigh": vector_parameter("Thigh", (9.0, 0.0, 92.0), -1800, 400),
    "Foot": vector_parameter("Foot", (14.0, 0.0, 8.0), -1800, 600),
}

# x: sleeve, y: trousers, z: shoe. Each is 0 or 1.
zone_code = """
float3 Mirrored = float3(abs(Position.x), Position.y, Position.z);
float3 ArmDirection = Hand - UpperArm;
float AlongArm = dot(Mirrored - UpperArm, ArmDirection) / dot(ArmDirection, ArmDirection);
float ArmDistance = length(Mirrored - UpperArm - ArmDirection * saturate(AlongArm));
float3 LegDirection = Foot - Thigh;
float AlongLeg = dot(Mirrored - Thigh, LegDirection) / dot(LegDirection, LegDirection);
float LegDistance = length(Mirrored - Thigh - LegDirection * saturate(AlongLeg));
float IsArm = ArmDistance < LegDistance ? 1.0 : 0.0;
float Sleeve = IsArm * step(0.25, AlongArm) * step(AlongArm, 0.97) * step(ArmDistance, 13.0);
float Shoe = (1.0 - IsArm) * step(Position.z, Foot.z + 7.0);
float Trousers = (1.0 - IsArm) * (1.0 - Shoe) * step(Position.z, Thigh.z + 10.0);
return float3(Sleeve, Trousers, Shoe);
"""
position = add_node(unreal.MaterialExpressionPreSkinnedPosition, -1800, -200)


def zone_inputs(position_node):
    inputs = {"Position": (position_node, "")}
    inputs.update({joint_name: (joint_node, "") for joint_name, joint_node in joints.items()})
    return inputs


# The layer sits a little outside the skin, more so at the shoes.
vertex_zone = custom_node(zone_code, unreal.CustomMaterialOutputType.CMOT_FLOAT3, zone_inputs(position), -1300, 600)
vertex_normal = add_node(unreal.MaterialExpressionVertexNormalWS, -1300, 800)
offset = custom_node("return Normal * (0.45 * max(Zone.x, Zone.y) + 0.8 * Zone.z);",
                     unreal.CustomMaterialOutputType.CMOT_FLOAT3,
                     {"Zone": (vertex_zone, ""), "Normal": (vertex_normal, "")}, -900, 700)
editing_library.connect_material_property(offset, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)

pixel_position = add_node(unreal.MaterialExpressionVertexInterpolator, -1500, -200)
connect(position, pixel_position, "")
pixel_zone = custom_node(zone_code, unreal.CustomMaterialOutputType.CMOT_FLOAT3, zone_inputs(pixel_position), -1300, 0)

mask = custom_node("return saturate(Zone.x + Zone.y + Zone.z);", unreal.CustomMaterialOutputType.CMOT_FLOAT1,
                   {"Zone": (pixel_zone, "")}, -900, 200)
editing_library.connect_material_property(mask, "", unreal.MaterialProperty.MP_OPACITY_MASK)

color = custom_node(
    "float Weave = 0.9 + 0.1 * sin(Position.z * 14.0) * sin((Position.x + Position.y) * 14.0);\n"
    "return (Sleeves * Zone.x + Trousers * Zone.y + Shoes * Zone.z) * lerp(Weave, 1.0, Zone.z);",
    unreal.CustomMaterialOutputType.CMOT_FLOAT3,
    {
        "Position": (pixel_position, ""),
        "Zone": (pixel_zone, ""),
        "Sleeves": (vector_parameter("SleeveColor", (0.42, 0.36, 0.27), -1300, -500), ""),
        "Trousers": (vector_parameter("TrouserColor", (0.09, 0.06, 0.04), -1300, -350), ""),
        "Shoes": (vector_parameter("ShoeColor", (0.045, 0.022, 0.01), -1300, -200), ""),
    }, -900, -200)
editing_library.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
roughness = custom_node("return lerp(0.95, 0.55, Zone.z);", unreal.CustomMaterialOutputType.CMOT_FLOAT1,
                        {"Zone": (pixel_zone, "")}, -900, 50)
editing_library.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)

editing_library.layout_material_expressions(material)
editing_library.recompile_material(material)
if not asset_library.save_asset(material_path, only_if_is_dirty=False):
    raise RuntimeError(f"Could not save {material_path}")
unreal.log(f"Saved {material_path}")
