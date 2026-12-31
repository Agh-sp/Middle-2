[CmdletBinding()]
param(
    [string]$Configuration = 'Release',
    [string]$GameDirectory = (Join-Path $PSScriptRoot '..\hypersomnia'),
    [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\publish_new'),
    [string]$GameVersion = '',
    [string]$ReleaseNotesPath = '',
    [switch]$SkipZip
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'

$launcherProject = Join-Path $PSScriptRoot 'Launcher.csproj'
$gameRoot = (Resolve-Path $GameDirectory).ProviderPath
$outputRoot = [IO.Path]::GetFullPath($OutputDirectory)
if ([string]::IsNullOrWhiteSpace($GameVersion)) {
    $gitVersion = & git -C $PSScriptRoot rev-parse '--short=12' HEAD 2>$null
    if ($LASTEXITCODE -eq 0 -and -not [string]::IsNullOrWhiteSpace([string]$gitVersion)) {
        $GameVersion = ([string]$gitVersion).Trim()
    } else { $GameVersion = 'local-' + (Get-Date -Format 'yyyyMMddHHmmss') }
}
if ([string]::IsNullOrWhiteSpace($ReleaseNotesPath)) {
    $ReleaseNotesPath = Join-Path $gameRoot 'release_notes.txt'
}
elseif (-not [IO.Path]::IsPathRooted($ReleaseNotesPath)) {
    $ReleaseNotesPath = [IO.Path]::GetFullPath((Join-Path (Get-Location) $ReleaseNotesPath))
}

$staging = Join-Path ([IO.Path]::GetTempPath()) ('MD2_Release_' + [guid]::NewGuid().ToString('N'))
$launcherOutput = Join-Path $staging 'launcher-build'
$gameStage = Join-Path $staging 'hypersomnia'
try {
    New-Item -ItemType Directory -Force $outputRoot, $launcherOutput, $gameStage | Out-Null

    Write-Host 'Publishing single-file Windows launcher…'
    & dotnet publish $launcherProject -c $Configuration -r win-x64 --self-contained false -p:PublishSingleFile=true -p:IncludeNativeLibrariesForSelfExtract=true -o $launcherOutput
    if ($LASTEXITCODE -ne 0) { throw "dotnet publish failed with exit code $LASTEXITCODE" }
    $builtLauncher = Join-Path $launcherOutput 'Launcher.exe'
    if (-not (Test-Path $builtLauncher)) { throw "Launcher.exe not produced at $builtLauncher" }

    Write-Host 'Staging game payload and excluding mutable runtime data…'
    $excludedRoots = @('user', 'logs', 'cache', '.git')
    $sourceFiles = Get-ChildItem -LiteralPath $gameRoot -File -Recurse -Force | Where-Object {
            $relative = $_.FullName.Substring($gameRoot.Length).TrimStart([char[]]@('\', '/')).Replace('\', '/')
        $first = ($relative -split '[\\/]')[0]
        $excludedRoots -notcontains $first -and
            $_.Extension -notin @('.md', '.markdown') -and
            $_.Name -notmatch '^(CHANGELOG|CONTRIBUTING|README)(\.|$)'
    }
    foreach ($source in $sourceFiles) {
        $relative = $source.FullName.Substring($gameRoot.Length).TrimStart([char[]]@('\', '/'))
        $destination = Join-Path $gameStage $relative
        New-Item -ItemType Directory -Force (Split-Path -Parent $destination) | Out-Null
        Copy-Item -LiteralPath $source.FullName -Destination $destination -Force
    }
    Write-Host 'Encrypting staged JSON configuration and assets…'
    $jsonKey = [Text.Encoding]::UTF8.GetBytes('MD2-json-obfuscation-key-v1-32b!')
    $jsonMagic = [byte[]]@(0x4D, 0x44, 0x32, 0x45, 0x4E, 0x43, 0x01)
    foreach ($jsonFile in (Get-ChildItem -LiteralPath $gameStage -Filter '*.json' -File -Recurse -Force)) {
        $plain = [IO.File]::ReadAllBytes($jsonFile.FullName)
        $hmac = [Security.Cryptography.HMACSHA256]::new($jsonKey)
        try { $mac = $hmac.ComputeHash($plain) } finally { $hmac.Dispose() }
        $cipher = New-Object byte[] $plain.Length
        for ($i = 0; $i -lt $plain.Length; $i++) {
            $positionMask = (($i * 31 + 0x5A) -band 0xFF)
            $blockMask = (($i -shr 3) -band 0xFF)
            $cipher[$i] = [byte]($plain[$i] -bxor $jsonKey[$i % $jsonKey.Length] -bxor $positionMask -bxor $blockMask)
        }
        $packed = New-Object byte[] ($jsonMagic.Length + $mac.Length + $cipher.Length)
        [Array]::Copy($jsonMagic, 0, $packed, 0, $jsonMagic.Length)
        [Array]::Copy($mac, 0, $packed, $jsonMagic.Length, $mac.Length)
        [Array]::Copy($cipher, 0, $packed, $jsonMagic.Length + $mac.Length, $cipher.Length)
        [IO.File]::WriteAllBytes($jsonFile.FullName, $packed)
        [Array]::Clear($plain, 0, $plain.Length)
    }
    $gameExe = Join-Path $gameStage 'middleeastdefense2.exe'
    if (-not (Test-Path $gameExe)) { throw "Required game executable missing: $gameExe" }
    if (-not (Test-Path (Join-Path $gameStage 'default_config.json'))) { throw 'default_config.json missing from game payload.' }
    if (-not (Test-Path (Join-Path $gameStage 'content'))) { throw 'content directory missing from game payload.' }

    $gameZip = Join-Path $outputRoot 'game.zip'
    if ($SkipZip) {
        if (-not (Test-Path -LiteralPath $gameZip)) {
            throw '-SkipZip requires an existing baseline game.zip in OutputDirectory; seed it from the currently deployed archive first.'
        }
        Write-Host 'SkipZip is set: keeping the baseline game.zip for a delta deployment.'
    }
    else {
        Remove-Item -LiteralPath $gameZip -Force -ErrorAction SilentlyContinue
        $sevenZip = Get-Command 7z -ErrorAction SilentlyContinue
        if ($sevenZip) {
            Push-Location $staging
            try {
                & $sevenZip.Source a -tzip $gameZip 'hypersomnia' '-mx=7' | Out-Null
                if ($LASTEXITCODE -ne 0) { throw "7z packaging failed with exit code $LASTEXITCODE" }
            }
            finally { Pop-Location }
        }
        else {
            Compress-Archive -LiteralPath $gameStage -DestinationPath $gameZip -CompressionLevel Optimal
        }
    }

    $filesRoot = Join-Path $outputRoot 'files'
    Remove-Item -LiteralPath $filesRoot -Recurse -Force -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $filesRoot | Out-Null
    $fileEntries = @(
        Get-ChildItem -LiteralPath $gameStage -File -Recurse | Sort-Object FullName | ForEach-Object {
            $relative = $_.FullName.Substring($gameStage.Length).TrimStart([char[]]@('\', '/')).Replace('\', '/')
            $destination = Join-Path $filesRoot ($relative.Replace('/', [IO.Path]::DirectorySeparatorChar))
            New-Item -ItemType Directory -Force (Split-Path -Parent $destination) | Out-Null
            Copy-Item -LiteralPath $_.FullName -Destination $destination -Force
            [ordered]@{ path = $relative; sha256 = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant() }
        }
    )
    if ($fileEntries.Count -eq 0) { throw 'Refusing to publish an empty files list.' }

    Copy-Item -LiteralPath $builtLauncher -Destination (Join-Path $outputRoot 'Launcher.exe') -Force
    Copy-Item -LiteralPath $gameExe -Destination (Join-Path $outputRoot 'middleeastdefense2.exe') -Force
    [xml]$launcherProjectXml = Get-Content -LiteralPath $launcherProject -Raw
    $launcherVersion = $launcherProjectXml.Project.PropertyGroup | Where-Object { $_.Version } | Select-Object -First 1 -ExpandProperty Version
    if ([string]::IsNullOrWhiteSpace($launcherVersion)) { throw 'Could not read <Version> from Launcher.csproj.' }
    $launcherUrl = 'https://middleeastdefense.ir/middleeastdefense2/downloads/Launcher.exe'
    $notes = if (Test-Path -LiteralPath $ReleaseNotesPath) {
        (Get-Content -LiteralPath $ReleaseNotesPath -Raw).Trim()
    } else { 'بهبودها و اصلاحات نسخهٔ جدید' }
    $manifest = [ordered]@{
        version = $GameVersion
        sha256 = (Get-FileHash -LiteralPath $gameZip -Algorithm SHA256).Hash.ToLowerInvariant()
        gameExeSha256 = (Get-FileHash -LiteralPath $gameExe -Algorithm SHA256).Hash.ToLowerInvariant()
        files = $fileEntries
        gameZip = 'game.zip'
        launcherVersion = $launcherVersion
        launcherUrl = $launcherUrl
        launcherSha256 = (Get-FileHash -LiteralPath (Join-Path $outputRoot 'Launcher.exe') -Algorithm SHA256).Hash.ToLowerInvariant()
        notes = $notes
    }
    $json = $manifest | ConvertTo-Json -Depth 8
    [IO.File]::WriteAllText((Join-Path $outputRoot 'version.json'), $json, [Text.UTF8Encoding]::new($false))

    Write-Host "Release assets written to $outputRoot"
    Write-Host "Version: $GameVersion | Launcher: $launcherVersion | Files: $($fileEntries.Count)"
}
finally {
    Remove-Item -LiteralPath $staging -Recurse -Force -ErrorAction SilentlyContinue
}
