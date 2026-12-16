"""Step 1 of import_characters.sh. Runs inside the Game Animation Sample project.

Writes the package names of every asset the game's characters need to the file named by
MEDIEVAL_ASSET_LIST. It follows hard references only: the sample also has soft references to
demo levels and characters that this game does not use.
"""
import os

import unreal

root_packages = [
    "/Game/Blueprints/SandboxCharacter_CMC",
    "/Game/Blueprints/RetargetedCharacters/BP_Echo",
    "/Game/MetaHumans/Kellan/BP_Kellan",
    # These copy the animation onto each character's own skeleton. ABP_GenericRetarget loads them by path at runtime.
    "/Game/Characters/Echo/Rigs/RTG_UEFN_to_Echo",
    "/Game/MetaHumans/Common/Common/Rigs/RTG_UEFN_to_Metahuman_nrw",
]

asset_registry = unreal.AssetRegistryHelpers.get_asset_registry()
asset_registry.search_all_assets(True)
dependency_options = unreal.AssetRegistryDependencyOptions(
    include_soft_package_references=False,
    include_hard_package_references=True,
    include_searchable_names=False,
    include_soft_management_references=False,
    include_hard_management_references=False,
)

needed_packages = set()
packages_to_visit = list(root_packages)
while packages_to_visit:
    package_name = packages_to_visit.pop()
    if package_name in needed_packages:
        continue
    needed_packages.add(package_name)
    for dependency_name in asset_registry.get_dependencies(package_name, dependency_options) or []:
        dependency_name = str(dependency_name)
        if dependency_name.startswith("/Game/"):
            packages_to_visit.append(dependency_name)

with open(os.environ["MEDIEVAL_ASSET_LIST"], "w") as asset_list_file:
    asset_list_file.write("\n".join(sorted(needed_packages)) + "\n")
unreal.log(f"Listed {len(needed_packages)} packages")
