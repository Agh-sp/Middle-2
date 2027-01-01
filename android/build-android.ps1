[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string] $Configuration = 'Debug'
)

$ErrorActionPreference = 'Stop'
$androidRoot = $PSScriptRoot
$repoRoot = Split-Path -Parent $androidRoot
$appRoot = Join-Path $androidRoot 'app'
$assetsRoot = Join-Path $appRoot 'src/main/assets'
$gameRoot = Join-Path $repoRoot 'hypersomnia'

if (-not (Test-Path (Join-Path $androidRoot 'SDL2/android-project/app/src/main/java/org/libsdl/app/SDLActivity.java'))) {
    throw 'SDL2 submodule is missing. Run: git submodule update --init --recursive'
}
foreach ($required in @('content', 'detail', 'default_config.json')) {
    if (-not (Test-Path (Join-Path $gameRoot $required))) {
        throw "Required game asset source is missing: hypersomnia/$required"
    }
}

$sdk = if ($env:ANDROID_SDK_ROOT) { $env:ANDROID_SDK_ROOT } else { $env:ANDROID_HOME }
if (-not $sdk -or -not (Test-Path $sdk)) {
    throw 'Set ANDROID_SDK_ROOT (or ANDROID_HOME) to an installed Android SDK.'
}
if (-not (Get-Command java -ErrorAction SilentlyContinue)) {
    throw 'JDK 17 is required. Install it and make sure java is on PATH.'
}

$gradleWrapper = Join-Path $androidRoot 'gradlew.bat'
if (Test-Path $gradleWrapper) {
    $gradle = $gradleWrapper
} else {
    $gradleCommand = Get-Command gradle -ErrorAction SilentlyContinue
    if (-not $gradleCommand) {
        throw 'Gradle is not installed and the repository has no Gradle wrapper. Install Gradle 8.9 or use Android Studio.'
    }
    $gradle = $gradleCommand.Source
}

# Prepare the same deterministic MD2ENC assets consumed by CI.
$assetPrep = Join-Path $androidRoot 'prepare-assets.py'
$pythonCommand = Get-Command python -ErrorAction SilentlyContinue
if (-not $pythonCommand) { $pythonCommand = Get-Command python3 -ErrorAction SilentlyContinue }
if (-not $pythonCommand) { throw 'Python 3 is required to prepare encrypted Android assets.' }
& $pythonCommand.Source $assetPrep --source-root $gameRoot --output-dir $assetsRoot
if ($LASTEXITCODE -ne 0) { throw "Android asset preparation failed with exit code $LASTEXITCODE" }

$task = "assemble$Configuration"
Push-Location $androidRoot
try {
    & $gradle --no-daemon ":app:$task"
    if ($LASTEXITCODE -ne 0) {
        throw "Gradle task $task failed with exit code $LASTEXITCODE"
    }

    $variant = $Configuration.ToLowerInvariant()
    $apk = Join-Path $appRoot "build/outputs/apk/$variant/app-$variant.apk"
    if (-not (Test-Path $apk)) {
        throw "Gradle completed but APK was not found at $apk"
    }

    $outputDir = Join-Path $repoRoot 'publish_android'
    New-Item -ItemType Directory -Force -Path $outputDir | Out-Null
    $output = Join-Path $outputDir 'MiddleEastDefense2.apk'
    Copy-Item -Force $apk $output
    Write-Host "APK ready: $output"
}
finally {
    Pop-Location
}
