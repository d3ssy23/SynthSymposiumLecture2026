#!/usr/bin/env bash
set -euo pipefail

# Lesson-friendly build script (simple defaults):
# - If you pass no JUCE path, it uses /Users/dessy/JUCE
# - Builds VST3 target by default (fast, works with AudioPluginHost scan)
# - Optional: also build JUCE AudioPluginHost
#
# Usage:
#   ./build.sh
#   ./build.sh --build-host
#   ./build.sh /path/to/JUCE
#   ./build.sh /path/to/JUCE --build-host

DEFAULT_JUCE_PATH="/Users/dessy/JUCE"
JUCE_PATH="${DEFAULT_JUCE_PATH}"
BUILD_HOST="false"

for arg in "$@"; do
  if [[ "${arg}" == "--build-host" ]]; then
    BUILD_HOST="true"
  else
    JUCE_PATH="${arg}"
  fi
done

if [[ ! -d "${JUCE_PATH}/modules" ]]; then
  echo "Error: '${JUCE_PATH}' does not look like a JUCE root (missing modules/)."
  exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"

echo "==> Configuring SimpleSaturatorStepByStep"
cmake -S "${SCRIPT_DIR}" -B "${BUILD_DIR}" \
  -DJUCE_SOURCE_DIR="${JUCE_PATH}" \
  -DCMAKE_PREFIX_PATH="${JUCE_PATH}"

echo "==> Building SimpleSaturatorStepByStep VST3 target"
cmake --build "${BUILD_DIR}" --config Release --target SimpleSaturatorStepByStep_VST3

echo "==> Plugin build complete."

VST3_SOURCE="${BUILD_DIR}/SimpleSaturatorStepByStep_artefacts/VST3/SimpleSaturatorStepByStep.vst3"
VST3_INSTALL_DIR="${HOME}/Library/Audio/Plug-Ins/VST3"
VST3_INSTALLED="${VST3_INSTALL_DIR}/SimpleSaturatorStepByStep.vst3"

if [[ ! -d "${VST3_SOURCE}" ]]; then
  echo "Error: built VST3 bundle not found at ${VST3_SOURCE}"
  exit 1
fi

mkdir -p "${VST3_INSTALL_DIR}"
rm -rf "${VST3_INSTALLED}"
cp -R "${VST3_SOURCE}" "${VST3_INSTALLED}"
echo "==> Installed VST3 to ${VST3_INSTALLED}"

if [[ "${BUILD_HOST}" == "true" ]]; then
  if [[ ! -f "${JUCE_PATH}/CMakeLists.txt" ]]; then
    echo "Error: JUCE root CMakeLists not found at ${JUCE_PATH}"
    exit 1
  fi

  # AudioPluginHost's CMake file must be configured through JUCE root,
  # because JUCE injects helper functions (juce_add_gui_app, etc.) there.
  HOST_BUILD_DIR="${SCRIPT_DIR}/build-audiopluginhost"
  echo "==> Configuring AudioPluginHost (from JUCE root)"
  cmake -S "${JUCE_PATH}" -B "${HOST_BUILD_DIR}" \
    -DJUCE_BUILD_EXTRAS=ON \
    -DJUCE_BUILD_EXAMPLES=OFF

  echo "==> Building AudioPluginHost"
  cmake --build "${HOST_BUILD_DIR}" --config Release --target AudioPluginHost

  echo "==> AudioPluginHost build complete."

  HOST_APP_PATH="${HOST_BUILD_DIR}/extras/AudioPluginHost/AudioPluginHost_artefacts/AudioPluginHost.app"
  if [[ -d "${HOST_APP_PATH}" ]]; then
    echo "==> Launching AudioPluginHost"
    open "${HOST_APP_PATH}"
  else
    echo "Warning: AudioPluginHost.app not found at:"
    echo "${HOST_APP_PATH}"
  fi
fi

echo "VST3 bundle:"
echo "${BUILD_DIR}/SimpleSaturatorStepByStep_artefacts/VST3/SimpleSaturatorStepByStep.vst3"
echo "Done."

