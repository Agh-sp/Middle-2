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

# Android's ordinary file APIs need these files in the private app directory at runtime.
# The activity extracts this packaged tree before SDL starts. JSON uses the same MD2ENC
# wire format and key as src/augs/filesystem/md2_json_encryption.h.
if (Test-Path $assetsRoot) { Remove-Item -Recurse -Force $assetsRoot }
New-Item -ItemType Directory -Force -Path $assetsRoot | Out-Null
Copy-Item -Recurse -Force (Join-Path $gameRoot 'content') $assetsRoot
Copy-Item -Recurse -Force (Join-Path $gameRoot 'detail') $assetsRoot
Copy-Item -Force (Join-Path $gameRoot 'default_config.json') $assetsRoot

$key = [System.Text.Encoding]::UTF8.GetBytes('MD2-json-obfuscation-key-v1-32b!')
$magic = [byte[]](77, 68, 50, 69, 78, 67, 1)
foreach ($file in Get-ChildItem -Path $assetsRoot -Filter '*.json' -File -Recurse) {
    $plain = [System.IO.File]::ReadAllBytes($file.FullName)
    $alreadyEncrypted = $plain.Length -ge $magic.Length
    if ($alreadyEncrypted) {
        for ($i = 0; $i -lt $magic.Length; ++$i) {
            if ($plain[$i] -ne $magic[$i]) { $alreadyEncrypted = $false; break }
        }
    }
    if ($alreadyEncrypted) { continue }
    $hmac = [System.Security.Cryptography.HMACSHA256]::new($key)
    try { $mac = $hmac.ComputeHash($plain) } finally { $hmac.Dispose() }
    $cipher = [byte[]]::new($plain.Length)
    for ($i = 0; $i -lt $plain.Length; ++$i) {
        $keyByte = $key[$i % $key.Length]
        $positionMask = [byte](($i * 31 + 0x5a) -band 0xff)
        $blockMask = [byte](($i -shr 3) -band 0xff)
        $cipher[$i] = [byte]($plain[$i] -bxor $keyByte -bxor $positionMask -bxor $blockMask)
    }
    $encoded = [byte[]]::new($magic.Length + $mac.Length + $cipher.Length)
    [Array]::Copy($magic, 0, $encoded, 0, $magic.Length)
    [Array]::Copy($mac, 0, $encoded, $magic.Length, $mac.Length)
    [Array]::Copy($cipher, 0, $encoded, $magic.Length + $mac.Length, $cipher.Length)
    [System.IO.File]::WriteAllBytes($file.FullName, $encoded)
}

$hashLines = foreach ($file in Get-ChildItem -Path $assetsRoot -File -Recurse | Sort-Object FullName) {
    $relative = $file.FullName.Substring($assetsRoot.Length).TrimStart('\', '/') -replace '\\', '/'
    $hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $file.FullName).Hash.ToLowerInvariant()
    "$hash  $relative"
}
[System.IO.File]::WriteAllLines((Join-Path $assetsRoot 'asset_manifest.sha256'), $hashLines, [System.Text.UTF8Encoding]::new($false))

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
