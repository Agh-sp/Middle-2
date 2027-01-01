[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string] $Configuration = 'Debug'
)

$ErrorActionPreference = 'Stop'
$androidRoot = $PSScriptRoot
$repoRoot = Split-Path -Parent $androidRoot

if (-not (Test-Path (Join-Path $androidRoot 'SDL2/android-project/app/src/main/java/org/libsdl/app/SDLActivity.java'))) {
    throw 'SDL2 submodule is missing. Run: git submodule update --init --recursive'
}

$sdk = if ($env:ANDROID_SDK_ROOT) { $env:ANDROID_SDK_ROOT } else { $env:ANDROID_HOME }
if (-not $sdk -or -not (Test-Path $sdk)) {
    throw 'Set ANDROID_SDK_ROOT (or ANDROID_HOME) to an installed Android SDK.'
}

$gradleWrapper = Join-Path $androidRoot 'gradlew.bat'
if (Test-Path $gradleWrapper) {
    $gradle = $gradleWrapper
} else {
    $gradle = (Get-Command gradle -ErrorAction SilentlyContinue).Source
    if (-not $gradle) {
        throw 'Gradle is not installed and the repository has no Gradle wrapper. Install Gradle 8.9 or use Android Studio.'
    }
}

$task = "assemble$Configuration"
Push-Location $androidRoot
try {
    & $gradle --no-daemon ":app:$task"
    if ($LASTEXITCODE -ne 0) {
        throw "Gradle task $task failed with exit code $LASTEXITCODE"
    }

    $variant = $Configuration.ToLowerInvariant()
    $apk = Join-Path $androidRoot "app/build/outputs/apk/$variant/app-$variant.apk"
    if (-not (Test-Path $apk)) {
        throw "Gradle completed but APK was not found at $apk"
    }

    $outputDir = Join-Path $androidRoot 'build'
    New-Item -ItemType Directory -Force -Path $outputDir | Out-Null
    $output = Join-Path $outputDir 'MiddleEastDefense2.apk'
    Copy-Item -Force $apk $output
    Write-Host "APK ready: $output"
}
finally {
    Pop-Location
}
