#!/usr/bin/env bash
# Builds the editor target on macOS. Needs Xcode and Unreal Engine 5.8 (or set UE_ROOT).
set -euo pipefail
UE_ROOT="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.8}"
PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
"$UE_ROOT/Engine/Build/BatchFiles/Mac/Build.sh" MedievalPOCEditor Mac Development \
  -Project="$PROJECT_DIR/MedievalPOC.uproject" -WaitMutex
echo "Build finished. Open MedievalPOC.uproject and press Play."
