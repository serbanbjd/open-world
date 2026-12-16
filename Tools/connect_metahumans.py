"""Second step of create_metahumans.sh. Connects each MetaHuman to the game.

The body copies the movement of the hidden sample character, and the hair gets a natural colour.
"""
import unreal

RETARGET_ANIMATION = "/Game/Blueprints/RetargetedCharacters/ABP_GenericRetarget.ABP_GenericRetarget_C"
RETARGETER_NAME = "RTG_UEFN_to_Metahuman_nrw"  # The animation finds its retargeter by the body's component tag.
BUILD_FOLDER = "/Game/People"
# Person -> how dark (0 to 1), how red (0 to 1) and how grey (0 to 1) the hair is.
HAIR_COLORS = {
    "Hero": (0.85, 0.2, 0.0),
    "Maren": (0.35, 0.1, 0.8),
    "Tomas": (0.6, 0.2, 0.4),
    "Ilsa": (0.6, 0.65, 0.0),
    "Bren": (0.85, 0.2, 0.0),
    "Hedda": (0.3, 0.1, 0.95),
    "Pell": (0.3, 0.3, 0.0),
    "Aldric": (0.7, 0.35, 0.1),
}

asset_library = unreal.EditorAssetLibrary
subobject_subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
retarget_animation_class = unreal.load_class(None, RETARGET_ANIMATION)
if not retarget_animation_class:
    raise RuntimeError(f"{RETARGET_ANIMATION} is missing. Run Tools/import_characters.sh first.")


def find_body(blueprint):
    for subobject_handle in subobject_subsystem.k2_gather_subobject_data_for_blueprint(blueprint):
        subobject_data = subobject_subsystem.k2_find_subobject_data_from_handle(subobject_handle)
        component = unreal.SubobjectDataBlueprintFunctionLibrary.get_associated_object(subobject_data)
        if isinstance(component, unreal.SkeletalMeshComponent) and component.get_name().startswith("Body"):
            return component
    raise RuntimeError(f"{blueprint.get_name()} has no body")


def color_hair(person_name):
    darkness, redness, greyness = HAIR_COLORS[person_name]
    material_library = unreal.MaterialEditingLibrary
    for asset_path in asset_library.list_assets(f"{BUILD_FOLDER}/{person_name}/Grooms", recursive=False):
        hair_material = unreal.load_asset(asset_path)
        if not isinstance(hair_material, unreal.MaterialInstanceConstant):
            continue
        scalar_names = {str(name) for name in material_library.get_scalar_parameter_names(hair_material)}
        vector_names = {str(name) for name in material_library.get_vector_parameter_names(hair_material)}
        scalar_values = {"hairMelanin": darkness, "hairRedness": redness, "WhiteAmount": greyness}
        vector_values = {"hairDye": unreal.LinearColor(1, 1, 1, 1)}
        for dyed_part in ("Ombre", "Highlights", "Region"):
            scalar_values[f"{dyed_part}Melanin"] = darkness
            scalar_values[f"{dyed_part}Redness"] = redness
            vector_values[f"{dyed_part}hairDye"] = unreal.LinearColor(1, 1, 1, 1)
        for parameter_name, value in scalar_values.items():
            if parameter_name in scalar_names:
                material_library.set_material_instance_scalar_parameter_value(hair_material, parameter_name, value)
        for parameter_name, value in vector_values.items():
            if parameter_name in vector_names:
                material_library.set_material_instance_vector_parameter_value(hair_material, parameter_name, value)
        material_library.update_material_instance(hair_material)
        asset_library.save_asset(asset_path, only_if_is_dirty=False)


connected_count = 0
for asset_path in asset_library.list_assets(BUILD_FOLDER, recursive=True):
    asset_name = asset_path.split(".")[-1]
    if not asset_name.startswith("BP_") or asset_path.count("/") != 4:
        continue
    blueprint = unreal.load_asset(asset_path)
    body_component = find_body(blueprint)
    body_component.set_editor_property("anim_class", retarget_animation_class)
    body_component.set_editor_property("component_tags", [RETARGETER_NAME])
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    if not asset_library.save_asset(asset_path, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save {asset_path}")
    color_hair(asset_name.removeprefix("BP_"))
    connected_count += 1
if connected_count == 0:
    raise RuntimeError(f"There are no MetaHumans in {BUILD_FOLDER}")
unreal.log_warning(f"Connected {connected_count} MetaHumans to the movement system")
