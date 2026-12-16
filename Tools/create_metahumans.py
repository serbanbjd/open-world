"""Creates the hero and the villagers as MetaHumans. Tools/create_metahumans.sh runs this inside the Unreal editor.

Each person starts from one of the ready-made people in MetaHuman Creator Core Data. Epic's servers rig the face and
send the skin textures, so this needs a network connection and an Epic sign-in. People who already exist are skipped.
"""
import os
import time
import traceback

import unreal

# Name in the game -> ready-made person to start from.
PEOPLE = {
    "Hero": "Jelena",
    "Maren": "Grace",
    "Tomas": "Walter",
    "Ilsa": "Vivian",
    "Bren": "Victor",
    "Hedda": "Sook-ja",
    "Pell": "Bo",
    "Aldric": "Bruce",
}
# Hairstyles that replace the ready-made person's own.
HAIRSTYLES = {
    "Ilsa": "WI_Hair_S_UpdoBuns",
    "Hedda": "WI_Hair_S_Updo",
    "Tomas": "WI_Hair_S_RecedeMessy",
}
HAIRSTYLE_FOLDER = "/MetaHumanCharacter/Optional/Grooms/Bindings/Hair"
PRESET_FOLDER = "/MetaHumanCharacter/Optional/Presets"
SOURCE_FOLDER = "/Game/PeopleSources"  # Editable originals. The game does not use them.
BUILD_FOLDER = "/Game/People"
RESULT_FILE = os.environ["MEDIEVAL_RESULT_FILE"]

start_seconds = time.time()
metahuman_subsystem = unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem)
asset_library = unreal.EditorAssetLibrary


def report(message):
    unreal.log(f"create_metahumans: {message}")
    with open(RESULT_FILE, "a") as result_file:
        result_file.write(f"{time.time() - start_seconds:.0f}s {message}\n")


def rig_and_download_skin(character):
    rig_request = unreal.MetaHumanCharacterAutoRiggingRequestParams()
    rig_request.blocking = True
    rig_request.report_progress = False
    rig_request.rig_type = unreal.MetaHumanRigType.JOINTS_ONLY
    metahuman_subsystem.request_auto_rigging(character, rig_request)

    texture_request = unreal.MetaHumanCharacterTextureRequestParams()
    texture_request.blocking = True
    texture_request.report_progress = False
    metahuman_subsystem.request_texture_sources(character, texture_request)


def choose_hairstyle(character, hairstyle_name):
    hairstyle = unreal.load_asset(f"{HAIRSTYLE_FOLDER}/{hairstyle_name}")
    hairstyle_key = character.internal_collection.try_add_item_from_wardrobe_item("Hair", hairstyle)
    if not hairstyle_key:
        raise RuntimeError(f"Could not add {hairstyle_name}")
    character.internal_collection.default_instance.set_single_slot_selection("Hair", hairstyle_key)


def assemble(character, person_name):
    build_parameters = unreal.MetaHumanCharacterEditorBuildParameters()
    build_parameters.pipeline_type = unreal.MetaHumanDefaultPipelineType.OPTIMIZED
    build_parameters.pipeline_quality = unreal.MetaHumanQualityLevel.MEDIUM
    build_parameters.absolute_build_path = BUILD_FOLDER
    build_parameters.common_folder_path = f"{BUILD_FOLDER}/Common"
    build_parameters.name_override = person_name
    build_parameters.enable_wardrobe_item_validation = False
    try:
        metahuman_subsystem.build_meta_human(character=character, params=build_parameters)
    except RuntimeError as build_warning:
        # Epic's face control board logs a link warning that Python raises as an error. The meshes are checked below.
        unreal.log_warning(str(build_warning))
    if not asset_library.list_assets(f"{BUILD_FOLDER}/{person_name}/Face"):
        raise RuntimeError(f"{person_name} was not assembled")


def create_person(person_name, preset_name):
    source_path = f"{SOURCE_FOLDER}/MHC_{person_name}"
    if asset_library.does_asset_exist(source_path):
        character = unreal.load_asset(source_path)
    else:
        preset_path = f"{PRESET_FOLDER}/{preset_name}"
        unreal.load_asset(preset_path)  # Plugin assets can only be duplicated once they are loaded.
        character = asset_library.duplicate_asset(preset_path, source_path)
    if person_name in HAIRSTYLES:
        choose_hairstyle(character, HAIRSTYLES[person_name])
        asset_library.save_asset(source_path, only_if_is_dirty=False)
    if not metahuman_subsystem.try_add_object_to_edit(character):
        raise RuntimeError(f"Could not edit {source_path}")
    try:
        if not metahuman_subsystem.can_build_meta_human(character=character):
            rig_and_download_skin(character)
            asset_library.save_asset(source_path, only_if_is_dirty=False)
            report(f"{person_name}: face rigged, skin downloaded")
        assemble(character, person_name)
    finally:
        if metahuman_subsystem.is_object_added_for_editing(character):
            metahuman_subsystem.remove_object_to_edit(character)
    asset_library.save_directory(BUILD_FOLDER, only_if_is_dirty=True)
    report(f"{person_name}: done")


try:
    for person_name, preset_name in PEOPLE.items():
        if not asset_library.does_asset_exist(f"{BUILD_FOLDER}/{person_name}/BP_{person_name}"):
            create_person(person_name, preset_name)
    report("ALL DONE")
except Exception:
    report("FAILED\n" + traceback.format_exc())
unreal.SystemLibrary.quit_editor()
