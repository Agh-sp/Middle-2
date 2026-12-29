[CmdletBinding()]
param(
    [string]$PublishDirectory = (Join-Path $PSScriptRoot '..\publish_new'),
    [string]$DownloadsDirectory = '/srv/middleeastdefense2/downloads',
    [string]$CurrentManifestUrl = 'https://middleeastdefense.ir/middleeastdefense2/downloads/version.json',
    [string]$RemoteHost = '',
    [string]$SshKeyPath = ''
)
$ErrorActionPreference = 'Stop'
$publishRoot = (Resolve-Path $PublishDirectory).Path
$newManifestPath = Join-Path $publishRoot 'version.json'
$newManifest = Get-Content -LiteralPath $newManifestPath -Raw | ConvertFrom-Json
if (-not $newManifest.files -or -not (Test-Path (Join-Path $publishRoot 'Launcher.exe'))) { throw 'publish_new is missing version.json, files/, or Launcher.exe.' }
if (-not (Test-Path (Join-Path $publishRoot 'files'))) { throw 'publish_new/files is missing.' }

try {
    $oldManifest = Invoke-RestMethod -Uri $CurrentManifestUrl -Method Get -TimeoutSec 30
}
catch {
    throw "Could not fetch the current server manifest from $CurrentManifestUrl. For the first deployment, publish a full release instead. $($_.Exception.Message)"
}
if (-not $oldManifest.files) { throw 'The currently deployed manifest has no files array; refusing to guess a delta.' }

function Get-SafeRelativePath([string]$Path) {
    if ([string]::IsNullOrWhiteSpace($Path) -or [IO.Path]::IsPathRooted($Path) -or $Path.Contains('\') -or $Path.Contains(':') -or
        $Path.Contains("`n") -or $Path.Contains("`r") -or $Path -match '[*?\[\]]') {
        throw "Unsafe or unsupported manifest path: $Path"
    }
    $parts = $Path.Split('/')
    if ($parts | Where-Object { $_ -in @('', '.', '..') }) { throw "Unsafe manifest path segment: $Path" }
    return ($parts -join '/')
}
function Get-ShellLiteral([string]$Value) {
    $singleQuoteEscape = "'" + '"' + "'" + '"' + "'"
    return "'" + $Value.Replace("'", $singleQuoteEscape) + "'"
}
function Invoke-Checked([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed with exit code $LASTEXITCODE" }
}

$oldByPath = [Collections.Generic.Dictionary[string,string]]::new([StringComparer]::Ordinal)
foreach ($entry in $oldManifest.files) {
    $path = Get-SafeRelativePath ([string]$entry.path)
    $oldByPath[$path] = ([string]$entry.sha256).ToLowerInvariant()
}
$newByPath = [Collections.Generic.Dictionary[string,string]]::new([StringComparer]::Ordinal)
$changed = [Collections.Generic.List[string]]::new()
foreach ($entry in $newManifest.files) {
    $path = Get-SafeRelativePath ([string]$entry.path)
    if ($newByPath.ContainsKey($path)) { throw "Duplicate path in new manifest: $path" }
    $hash = ([string]$entry.sha256).ToLowerInvariant()
    if ($hash -notmatch '^[0-9a-f]{64}$') { throw "Invalid SHA-256 in new manifest: $path" }
    $localFile = Join-Path (Join-Path $publishRoot 'files') ($path.Replace('/', [IO.Path]::DirectorySeparatorChar))
    if (-not (Test-Path -LiteralPath $localFile -PathType Leaf)) { throw "Published payload file is missing: files/$path" }
    $actual = (Get-FileHash -LiteralPath $localFile -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actual -ne $hash) { throw "Published payload hash does not match version.json: $path" }
    $newByPath[$path] = $hash
    if (-not $oldByPath.ContainsKey($path) -or $oldByPath[$path] -ne $hash) { $changed.Add($path) }
}
$removed = [Collections.Generic.List[string]]::new()
foreach ($path in $oldByPath.Keys) { if (-not $newByPath.ContainsKey($path)) { $removed.Add($path) } }
$removed.Sort([StringComparer]::Ordinal)
$changed.Sort([StringComparer]::Ordinal)
$launcherHashNew = (Get-FileHash -LiteralPath (Join-Path $publishRoot 'Launcher.exe') -Algorithm SHA256).Hash.ToLowerInvariant()
$launcherChanged = $launcherHashNew -ne ([string]$oldManifest.launcherSha256).ToLowerInvariant()
if (-not $newManifest.launcherSha256 -or $launcherHashNew -ne ([string]$newManifest.launcherSha256).ToLowerInvariant()) {
    throw 'Launcher.exe hash does not match launcherSha256 in the new manifest.'
}

$work = Join-Path ([IO.Path]::GetTempPath()) ('MD2_Delta_' + [guid]::NewGuid().ToString('N'))
$payloadRoot = Join-Path $work 'payload'
$remoteWork = '/tmp/md2-delta-' + [guid]::NewGuid().ToString('N')
New-Item -ItemType Directory -Force $payloadRoot, (Join-Path $payloadRoot 'hypersomnia') | Out-Null
try {
    foreach ($path in $changed) {
        $source = Join-Path (Join-Path $publishRoot 'files') ($path.Replace('/', [IO.Path]::DirectorySeparatorChar))
        $dest = Join-Path (Join-Path $payloadRoot 'hypersomnia') ($path.Replace('/', [IO.Path]::DirectorySeparatorChar))
        New-Item -ItemType Directory -Force (Split-Path -Parent $dest) | Out-Null
        Copy-Item -LiteralPath $source -Destination $dest -Force
    }
    Copy-Item -LiteralPath $newManifestPath -Destination (Join-Path $payloadRoot 'version.json') -Force
    if ($launcherChanged) { Copy-Item -LiteralPath (Join-Path $publishRoot 'Launcher.exe') -Destination (Join-Path $payloadRoot 'Launcher.exe') -Force }

    $changedArray = @($changed | ForEach-Object { Get-ShellLiteral $_ }) -join ' '
    $removedArray = @($removed | ForEach-Object { Get-ShellLiteral $_ }) -join ' '
    $downloadsQ = Get-ShellLiteral $DownloadsDirectory
    $remoteWorkQ = Get-ShellLiteral $remoteWork
    $remoteScript = @"
#!/usr/bin/env bash
set -euo pipefail
downloads=$downloadsQ
work=$remoteWorkQ
trap 'rm -rf -- "`$work"' EXIT
changed=($changedArray)
removed=($removedArray)
mkdir -p "`$work/payload" "`$downloads/files"
tar -xzf "`$work/delta.tar.gz" -C "`$work/payload"
[[ -f "`$downloads/game.zip" ]] || { echo 'Server game.zip missing; deploy a full release first.' >&2; exit 2; }
for rel in "`${changed[@]}"; do
  mkdir -p "`$downloads/files/`$(dirname -- "`$rel")"
  install -m 0644 "`$work/payload/hypersomnia/`$rel" "`$downloads/files/`$rel"
done
for rel in "`${removed[@]}"; do
  rm -f -- "`$downloads/files/`$rel"
done
if (( `${#changed[@]} > 0 )); then
  cd "`$work/payload"
  : > "`$work/zip-inputs.txt"
  for rel in "`${changed[@]}"; do
    mkdir -p "hypersomnia/`$(dirname -- "`$rel")"
    touch -d "@`$((`$(date +%s)+5))" -- "hypersomnia/`$rel"
    printf 'hypersomnia/%s\n' "`$rel" >> "`$work/zip-inputs.txt"
  done
  zip -u "`$downloads/game.zip" -@ < "`$work/zip-inputs.txt"
fi
if (( `${#removed[@]} > 0 )); then
  : > "`$work/zip-remove.txt"
  for rel in "`${removed[@]}"; do printf 'hypersomnia/%s\n' "`$rel" >> "`$work/zip-remove.txt"; done
  zip -d "`$downloads/game.zip" -@ < "`$work/zip-remove.txt" >/dev/null || true
fi
zip -T "`$downloads/game.zip" >/dev/null
launcherTmp="`$downloads/Launcher.exe.delta"
if [[ -f "`$work/payload/Launcher.exe" ]]; then
  expected=`$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["launcherSha256"])' "`$work/payload/version.json")
  actual=`$(sha256sum "`$work/payload/Launcher.exe" | cut -d' ' -f1)
  [[ "`$actual" == "`$expected" ]]
  install -m 0644 "`$work/payload/Launcher.exe" "`$launcherTmp"
  mv -f -- "`$launcherTmp" "`$downloads/Launcher.exe"
fi
python3 - "`$work/payload/version.json" "`$downloads/game.zip" "`$work/version.final.json" <<'PYTHON'
import hashlib, json, pathlib, sys
manifest_path, archive_path, output_path = map(pathlib.Path, sys.argv[1:])
data = json.loads(manifest_path.read_text(encoding='utf-8-sig'))
h = hashlib.sha256()
with archive_path.open('rb') as f:
    for block in iter(lambda: f.read(1024 * 1024), b''):
        h.update(block)
data['sha256'] = h.hexdigest()
output_path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
PYTHON
install -m 0644 "`$work/version.final.json" "`$downloads/version.json.delta"
mv -f -- "`$downloads/version.json.delta" "`$downloads/version.json"
rm -rf -- "`$work"
"@
    $remoteScriptPath = Join-Path $work 'deploy.sh'
    [IO.File]::WriteAllText($remoteScriptPath, ($remoteScript -replace "`r`n", "`n"), [Text.UTF8Encoding]::new($false))
    $tarPath = Join-Path $work 'delta.tar.gz'
    $tar = Get-Command tar -ErrorAction Stop
    Invoke-Checked $tar.Source @('-czf', $tarPath, '-C', $payloadRoot, '.')

    if ([string]::IsNullOrWhiteSpace($RemoteHost)) {
        if (-not $IsLinux -and $env:OS -eq 'Windows_NT') { throw 'Without -RemoteHost, run this script on the Linux server (zip, bash, and Python 3 are required).' }
        if (-not (Test-Path (Join-Path $DownloadsDirectory 'game.zip'))) { throw 'The server game.zip is missing; deploy a full release first.' }
        New-Item -ItemType Directory -Force $remoteWork | Out-Null
        Copy-Item -LiteralPath $tarPath -Destination (Join-Path $remoteWork 'delta.tar.gz') -Force
        Copy-Item -LiteralPath $remoteScriptPath -Destination (Join-Path $remoteWork 'deploy.sh') -Force
        $bash = Get-Command bash -ErrorAction Stop
        Invoke-Checked $bash.Source @((Join-Path $remoteWork 'deploy.sh'), $DownloadsDirectory, $remoteWork)
    }
    else {
        $sshArgs = @()
        if ($SshKeyPath) { $sshArgs += @('-i', $SshKeyPath) }
        $scpArgs = @()
        if ($SshKeyPath) { $scpArgs += @('-i', $SshKeyPath) }
        Invoke-Checked 'ssh' ($sshArgs + @($RemoteHost, "mkdir -p $remoteWork"))
        Invoke-Checked 'scp' ($scpArgs + @($tarPath, "${RemoteHost}:$remoteWork/delta.tar.gz"))
        Invoke-Checked 'scp' ($scpArgs + @($remoteScriptPath, "${RemoteHost}:$remoteWork/deploy.sh"))
        $remoteCommand = "bash $remoteWork/deploy.sh $downloadsQ $remoteWorkQ"
        Invoke-Checked 'ssh' ($sshArgs + @($RemoteHost, $remoteCommand))
    }

    Write-Host "Delta deployed. Changed files: $($changed.Count); removed files: $($removed.Count); Launcher.exe uploaded: $launcherChanged"
}
finally {
    Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue
    if ([string]::IsNullOrWhiteSpace($RemoteHost)) { Remove-Item -LiteralPath $remoteWork -Recurse -Force -ErrorAction SilentlyContinue }
}
