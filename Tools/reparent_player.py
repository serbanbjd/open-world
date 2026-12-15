"""Step 3 of import_characters.sh. Runs inside this project.

Makes the sample's character Blueprint a child of AMedievalCharacter, so it gets the quest,
gold, HUD and interaction code while keeping the sample's movement and motion matching.
"""
import unreal

blueprint_path = "/Game/Blueprints/SandboxCharacter_CMC"
blueprint = unreal.load_asset(blueprint_path)
unreal.BlueprintEditorLibrary.reparent_blueprint(blueprint, unreal.MedievalCharacter.static_class())
unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)

# The sample starts with the body facing the camera direction. This game turns the body to where you walk.
generated_class = unreal.load_class(None, f"{blueprint_path}.SandboxCharacter_CMC_C")
input_state = unreal.get_default_object(generated_class).get_editor_property("character_input_state")
input_state.set_editor_property("wants_to_strafe", False)
unreal.get_default_object(generated_class).set_editor_property("character_input_state", input_state)
if not isinstance(unreal.get_default_object(generated_class), unreal.MedievalCharacter):
    raise RuntimeError(f"{blueprint_path} was not reparented")
if not unreal.EditorAssetLibrary.save_asset(blueprint_path, only_if_is_dirty=False):
    raise RuntimeError(f"Could not save {blueprint_path}")
unreal.log(f"{blueprint_path} is now a child of MedievalCharacter")
