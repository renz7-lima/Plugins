param(
    [ValidateSet("Debug", "Release")]
    [string]$BuildType = "Release",
    [string]$BuildDir = "build",
    [switch]$WithPluginval
)

$ErrorActionPreference = "Stop"

Write-Host "==> Configurando ($BuildType) en $BuildDir"
cmake -S . -B $BuildDir -DSOLIS_BUILD_TESTS=ON
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "==> Compilando Kronoson Solis y tests"
cmake --build $BuildDir --config $BuildType --parallel
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "==> Ejecutando CTest"
ctest --test-dir $BuildDir -C $BuildType --output-on-failure
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

if ($WithPluginval) {
    $pluginvalExe = "tools\pluginval\pluginval.exe"
    if (-not (Test-Path $pluginvalExe)) {
        New-Item -ItemType Directory -Force -Path "tools\pluginval" | Out-Null
        Write-Host "==> Descargando pluginval_Windows.zip"
        Invoke-WebRequest `
            -Uri "https://github.com/Tracktion/pluginval/releases/latest/download/pluginval_Windows.zip" `
            -OutFile "tools\pluginval.zip"
        Expand-Archive -Force -Path "tools\pluginval.zip" -DestinationPath "tools\pluginval"
    }

    $vst3 = Get-ChildItem -Path "$BuildDir\KronosonSolis_artefacts" -Recurse -Directory -Filter "Solis.vst3" |
            Select-Object -First 1
    if ($null -eq $vst3) {
        Write-Error "No se encontro Solis.vst3 en $BuildDir\KronosonSolis_artefacts"
        exit 1
    }

    $valDir = Join-Path $BuildDir "validation"
    New-Item -ItemType Directory -Force -Path $valDir | Out-Null

    Write-Host "==> Validando VST3: $($vst3.FullName)"
    & $pluginvalExe validate --strictness-level 5 --output-dir $valDir $vst3.FullName
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

Write-Host "==> Completado"
