#!/usr/bin/env bash
# Creates the hero and the villagers as MetaHumans and connects them to the game.
#
# The results contain Epic's assets, so they are not in this repository (see .gitignore). First install
# "MetaHuman Creator Core Data" for your engine version from the Epic Games Launcher, run Tools/import_characters.sh,
# build this project and close Unreal. Then run:
#   Tools/create_metahumans.sh
# It takes about 10 minutes and 2 GB. Epic may ask you to sign in, in your browser, the first time.
# Without MetaHumans the game still runs, with the Game Animation Sample's characters.
set -euo pipefail
UE_ROOT="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}"
PROJECT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
EDITOR="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
LOG_FILE="$(mktemp)"
RESULT_FILE="$(mktemp)"
SCRIPT_LINK="$(mktemp -d)/create_metahumans.py"
export MEDIEVAL_RESULT_FILE="$RESULT_FILE"

fail() {
  grep -E "Error" "$LOG_FILE" | head -20 >&2 || true
  echo "$1 Full log: $LOG_FILE" >&2
  exit 1
}

if [ ! -f "$PROJECT_DIR/Content/Blueprints/RetargetedCharacters/ABP_GenericRetarget.uasset" ]; then
  echo "The animations are missing. Run Tools/import_characters.sh first." >&2
  exit 1
fi

echo "1/2 Creating the people (about a minute each)..."
# -ExecCmds cannot take a path with spaces, so give it a link instead.
ln -s "$PROJECT_DIR/Tools/create_metahumans.py" "$SCRIPT_LINK"
# MetaHuman can only bake skin textures in the full editor, so this is not a commandlet.
"$EDITOR" "$PROJECT_DIR/MedievalPOC.uproject" -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities \
  "-ExecCmds=py $SCRIPT_LINK" -RenderOffscreen -unattended -nosplash \
  "-ini:EditorSettings:[/Script/UnrealEd.EditorPerformanceSettings]:bThrottleCPUWhenNotForeground=False" \
  > "$LOG_FILE" 2>&1 || true
cat "$RESULT_FILE"
grep -q "ALL DONE" "$RESULT_FILE" || fail "Not everyone was created. Run this again to continue."

echo "2/2 Connecting them to the animations..."
"$EDITOR" "$PROJECT_DIR/MedievalPOC.uproject" -run=pythonscript -script="$PROJECT_DIR/Tools/connect_metahumans.py" \
  -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -unattended -nopause -nosplash \
  -AllowCommandletRendering > "$LOG_FILE" 2>&1 || fail "Could not connect them."
if grep -q "LogPython: Error" "$LOG_FILE"; then
  fail "Could not connect them."
fi
echo "Done. Open MedievalPOC.uproject and press Play."
