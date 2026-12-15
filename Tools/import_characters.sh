#!/usr/bin/env bash
# Copies the realistic characters and animations from Epic's free Game Animation Sample into this project.
#
# The assets are Epic's, so they are not in this repository (see .gitignore). Get the sample from Fab
# ("Game Animation Sample" > Create Project), build this project, close Unreal, then run:
#   Tools/import_characters.sh ["/path/to/GameAnimationSample"]
# Without the assets the game still runs, with the block characters.
set -euo pipefail
UE_ROOT="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
PROJECT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
SAMPLE_DIR="${1:-$HOME/Documents/Unreal Projects/GameAnimationSample}"
EDITOR="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
ASSET_LIST="$(mktemp)"
export MEDIEVAL_ASSET_LIST="$ASSET_LIST"

if [ ! -f "$SAMPLE_DIR/GameAnimationSample.uproject" ]; then
  echo "Game Animation Sample not found in: $SAMPLE_DIR" >&2
  exit 1
fi

run_python() {
  local log_file
  log_file="$(mktemp)"
  # Unreal exits with 0 even when the Python script fails, so look in the log too.
  if ! "$EDITOR" "$1" -run=pythonscript -script="$2" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities \
      -unattended -nopause -nosplash -AllowCommandletRendering > "$log_file" 2>&1 \
      || grep -q "LogPython: Error" "$log_file"; then
    grep -E "Error" "$log_file" | head -20 >&2
    echo "Full log: $log_file" >&2
    exit 1
  fi
}

echo "1/3 Listing the assets the characters need..."
run_python "$SAMPLE_DIR/GameAnimationSample.uproject" "$PROJECT_DIR/Tools/list_character_assets.py"

echo "2/3 Copying $(wc -l < "$ASSET_LIST" | tr -d ' ') assets..."
while IFS= read -r package_name; do
  relative_path="${package_name#/Game/}"
  mkdir -p "$PROJECT_DIR/Content/$(dirname "$relative_path")"
  for extension in uasset umap ubulk; do
    source_file="$SAMPLE_DIR/Content/$relative_path.$extension"
    if [ -f "$source_file" ]; then
      # -c makes an APFS clone, which takes no extra disk space. Fall back to a normal copy on other disks.
      cp -c "$source_file" "$PROJECT_DIR/Content/$relative_path.$extension" 2>/dev/null \
        || cp "$source_file" "$PROJECT_DIR/Content/$relative_path.$extension"
    fi
  done
done < "$ASSET_LIST"

echo "3/3 Connecting the character to the game's code..."
run_python "$PROJECT_DIR/MedievalPOC.uproject" "$PROJECT_DIR/Tools/reparent_player.py"
echo "Done. Open MedievalPOC.uproject and press Play."
