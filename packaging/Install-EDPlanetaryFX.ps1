[CmdletBinding(SupportsShouldProcess)]
param(
    [ValidateSet('Install', 'Rollback')][string]$Action = 'Install',
    [Parameter(Mandatory)][string]$GameDirectory,
    [Parameter(Mandatory)][string]$BackupDirectory,
    [switch]$ReplaceExisting
)
$ErrorActionPreference = 'Stop'
function Get-Digest([string]$Path) {
    (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash
}
function Assert-RegularFile([string]$Path) {
    $file = Get-Item -LiteralPath $Path -Force
    if ($file.PSIsContainer -or ($file.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Expected a regular file: $Path"
    }
}

$game = (Resolve-Path -LiteralPath $GameDirectory).ProviderPath
$executable = Join-Path $game 'EliteDangerous64.exe'
Assert-RegularFile $executable
foreach ($process in @(Get-Process -Name 'EliteDangerous64' -ErrorAction SilentlyContinue)) {
    if (!$process.Path -or $process.Path -ieq $executable) {
        throw 'Close Elite Dangerous in the selected directory before installing or rolling back.'
    }
}
$backupFull = [IO.Path]::GetFullPath($BackupDirectory)
$backupParent = (Resolve-Path -LiteralPath (Split-Path -Parent $backupFull)).ProviderPath
$backup = Join-Path $backupParent (Split-Path -Leaf $backupFull)
foreach ($path in @($game, $backupParent)) {
    $item = Get-Item -LiteralPath $path -Force
    while ($item) {
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
            throw "Use a directory without redirected path components: $path"
        }
        $item = $item.Parent
    }
}
if ($backup.Equals($game, [StringComparison]::OrdinalIgnoreCase) -or
    $backup.StartsWith($game.TrimEnd('\') + '\', [StringComparison]::OrdinalIgnoreCase)) {
    throw 'The backup directory must be outside the game directory.'
}
$dll = Join-Path $game 'd3d11.dll'
$config = Join-Path $game 'edworld.ini'
$stateFile = Join-Path $backup 'install.json'
foreach ($file in @($dll, $config)) {
    if (Test-Path -LiteralPath $file) { Assert-RegularFile $file }
}

if ($Action -eq 'Rollback') {
    if ((Get-Item -LiteralPath $backup -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) {
        throw 'The backup directory is redirected.'
    }
    Assert-RegularFile $stateFile
    $state = Get-Content -LiteralPath $stateFile -Raw | ConvertFrom-Json
    if (!$state -or $state.Schema -ne 1 -or $state.GameDirectory -ine $game) {
        throw 'The backup was created for a different game directory or installer.'
    }
    $original = Join-Path $backup 'd3d11.dll'
    if ($state.OriginalDll) {
        Assert-RegularFile $original
        if ((Get-Digest $original) -ne $state.OriginalDll) { throw 'The backup DLL failed SHA-256 verification.' }
    }
    $current = if (Test-Path -LiteralPath $dll) { Get-Digest $dll } else { '' }
    if ($current -and $current -ne $state.InstalledDll -and $current -ne $state.OriginalDll) {
        throw 'The game DLL has changed since installation. Review the current file before restoring this backup.'
    }
    if (!$PSCmdlet.ShouldProcess($game, 'Roll back EDPlanetaryFX')) { return }
    if ($state.OriginalDll) {
        if ($current -ne $state.OriginalDll) { Copy-Item -LiteralPath $original -Destination $dll -Force }
    } elseif ($current) {
        Remove-Item -LiteralPath $dll
    }
    if ($state.CreatedConfig -and (Test-Path -LiteralPath $config) -and (Get-Digest $config) -eq $state.InstalledConfig) {
        Remove-Item -LiteralPath $config
    }
    Write-Output "Rollback complete. Backup retained at $backup."
    return
}

if (Test-Path -LiteralPath $backup) { throw 'Choose a new backup directory for this installation.' }
$hadDll = Test-Path -LiteralPath $dll
if ($hadDll -and !$ReplaceExisting) { throw 'd3d11.dll already exists. Review the current graphics loader, then use -ReplaceExisting to back it up and replace it.' }
$hadConfig = Test-Path -LiteralPath $config
$manifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'SHA256SUMS.txt')
$packageHashes = @{}
foreach ($name in @('d3d11.dll', 'edworld.ini')) {
    $file = Join-Path $PSScriptRoot $name
    Assert-RegularFile $file
    $matching = @($manifest | Where-Object { $_ -match ('^[a-fA-F0-9]{64}  ' + [regex]::Escape($name) + '$') })
    $digest = Get-Digest $file
    if ($matching.Count -ne 1 -or $matching[0].Substring(0, 64) -ne $digest) {
        throw "Package SHA-256 verification failed: $name"
    }
    $packageHashes[$name] = $digest
}
if (!$PSCmdlet.ShouldProcess($game, 'Install EDPlanetaryFX')) { return }
[IO.Directory]::CreateDirectory($backup) | Out-Null
$original = Join-Path $backup 'd3d11.dll'
$oldHash = ''
if ($hadDll) {
    $oldHash = Get-Digest $dll
    Copy-Item -LiteralPath $dll -Destination $original
    if ((Get-Digest $original) -ne $oldHash) { throw 'Could not verify the backup.' }
}
$state = [ordered]@{
    Schema = 1
    GameDirectory = $game
    OriginalDll = $oldHash
    InstalledDll = $packageHashes['d3d11.dll']
    CreatedConfig = !$hadConfig
    InstalledConfig = $packageHashes['edworld.ini']
}
$state | ConvertTo-Json | Set-Content -LiteralPath $stateFile -Encoding utf8
# Stage both copies beside the destinations before swapping either file.
$tempDll = Join-Path $game ('.edplanetaryfx-' + [guid]::NewGuid().ToString('N') + '.dll.tmp')
$tempConfig = Join-Path $game ('.edplanetaryfx-' + [guid]::NewGuid().ToString('N') + '.ini.tmp')
$tempOriginal = $tempDll + '.old'
$created = $false
try {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'd3d11.dll') -Destination $tempDll
    if ((Get-Digest $tempDll) -ne $state.InstalledDll) { throw 'Staged DLL failed verification.' }
    if (!$hadConfig) {
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'edworld.ini') -Destination $tempConfig
        if ((Get-Digest $tempConfig) -ne $state.InstalledConfig) { throw 'Staged configuration failed verification.' }
        [IO.File]::Move($tempConfig, $config)
        $created = $true
    }
    if ($hadDll) {
        if ((Get-Digest $dll) -ne $oldHash) { throw 'The target DLL changed during installation.' }
        [IO.File]::Replace($tempDll, $dll, $tempOriginal)
    } else {
        [IO.File]::Move($tempDll, $dll)
    }
} catch {
    if ($created -and (Get-Digest $config) -eq $state.InstalledConfig) { Remove-Item -LiteralPath $config }
    throw
} finally {
    foreach ($temp in @($tempDll, $tempConfig, $tempOriginal)) {
        if (Test-Path -LiteralPath $temp) { Remove-Item -LiteralPath $temp }
    }
}
Write-Output "EDPlanetaryFX installed. Rollback files: $backup."
