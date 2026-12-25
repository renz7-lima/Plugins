#!/usr/bin/env bash
set -euo pipefail

BUILD_TYPE="${BUILD_TYPE:-Release}"
BUILD_DIR="${BUILD_DIR:-build}"
WITH_PLUGINVAL=0
WITH_AUVAL=0
SKIP_GUI_TESTS=0

for arg in "$@"; do
  case "$arg" in
    --debug)          BUILD_TYPE="Debug" ;;
    --with-pluginval) WITH_PLUGINVAL=1 ;;
    --with-auval)     WITH_AUVAL=1 ;;
    --skip-gui-tests) SKIP_GUI_TESTS=1 ;;
    *)
      echo "Uso: $0 [--debug] [--with-pluginval] [--with-auval] [--skip-gui-tests]" >&2
      exit 1
      ;;
  esac
done

CMAKE_EXTRA=()
if command -v ninja >/dev/null 2>&1; then
  CMAKE_EXTRA+=(-G Ninja)
fi

if [[ "$(uname -s)" == "Darwin" && -n "${SOLIS_OSX_ARCH:-}" ]]; then
  CMAKE_EXTRA+=("-DCMAKE_OSX_ARCHITECTURES=${SOLIS_OSX_ARCH}")
fi

echo "==> Configurando (${BUILD_TYPE}) en ${BUILD_DIR}"
cmake -S . -B "${BUILD_DIR}" \
  -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
  -DSOLIS_BUILD_TESTS=ON \
  "${CMAKE_EXTRA[@]}"

echo "==> Compilando Kronoson Solis y tests"
cmake --build "${BUILD_DIR}" --config "${BUILD_TYPE}" --parallel

echo "==> Ejecutando CTest"
if [[ "$(uname -s)" == "Linux" && -z "${DISPLAY:-}" ]] && command -v xvfb-run >/dev/null 2>&1; then
  xvfb-run -a ctest --test-dir "${BUILD_DIR}" -C "${BUILD_TYPE}" --output-on-failure
else
  ctest --test-dir "${BUILD_DIR}" -C "${BUILD_TYPE}" --output-on-failure
fi

if [[ "${WITH_PLUGINVAL}" -eq 1 ]]; then
  OS="$(uname -s)"
  PLUGINVAL_BIN=""
  if command -v pluginval >/dev/null 2>&1; then
    PLUGINVAL_BIN="$(command -v pluginval)"
  else
    mkdir -p tools/pluginval
    if [[ "${OS}" == "Darwin" ]]; then
      PLUGINVAL_ZIP="pluginval_macOS.zip"
      PLUGINVAL_BIN="tools/pluginval/pluginval.app/Contents/MacOS/pluginval"
    else
      PLUGINVAL_ZIP="pluginval_Linux.zip"
      PLUGINVAL_BIN="tools/pluginval/pluginval"
    fi
    if [[ ! -x "${PLUGINVAL_BIN}" ]]; then
      echo "==> Descargando pluginval (${PLUGINVAL_ZIP})"
      curl -fsSL "https://github.com/Tracktion/pluginval/releases/latest/download/${PLUGINVAL_ZIP}" -o tools/pluginval.zip
      unzip -qo tools/pluginval.zip -d tools/pluginval
      chmod +x "${PLUGINVAL_BIN}"
    fi
  fi

  VST3_PATH="$(find "${BUILD_DIR}/KronosonSolis_artefacts" -maxdepth 3 -name 'Solis.vst3' | head -n 1)"
  if [[ -z "${VST3_PATH}" ]]; then
    echo "ERROR: No se encontro Solis.vst3 en ${BUILD_DIR}/KronosonSolis_artefacts" >&2
    exit 1
  fi

  VAL_ARGS=(validate --strictness-level 5 --output-dir "${BUILD_DIR}/validation")
  if [[ "${SKIP_GUI_TESTS}" -eq 1 ]]; then
    VAL_ARGS+=(--skip-gui-tests)
  fi
  mkdir -p "${BUILD_DIR}/validation"

  echo "==> Validando VST3: ${VST3_PATH}"
  if [[ "${OS}" == "Linux" && -z "${DISPLAY:-}" ]] && command -v xvfb-run >/dev/null 2>&1; then
    xvfb-run -a "${PLUGINVAL_BIN}" "${VAL_ARGS[@]}" "${VST3_PATH}"
  else
    "${PLUGINVAL_BIN}" "${VAL_ARGS[@]}" "${VST3_PATH}"
  fi

  if [[ "${OS}" == "Darwin" ]]; then
    AU_PATH="$(find "${BUILD_DIR}/KronosonSolis_artefacts" -maxdepth 3 -name 'Solis.component' | head -n 1)"
    if [[ -n "${AU_PATH}" ]]; then
      echo "==> Validando AU: ${AU_PATH}"
      "${PLUGINVAL_BIN}" "${VAL_ARGS[@]}" "${AU_PATH}"
    fi
  fi
fi

if [[ "${WITH_AUVAL}" -eq 1 && "$(uname -s)" == "Darwin" ]]; then
  echo "==> Ejecutando auval (requiere Solis.component instalado en Audio/Plug-Ins/Components)"
  auval -v aufx Sols Kron
fi

echo "==> Completado"
