param([Parameter(Mandatory)][string]$Archive)
$ErrorActionPreference = 'Stop'
$Archive = (Resolve-Path -LiteralPath $Archive).Path
$work = Join-Path (Split-Path $PSScriptRoot -Parent) ('build/installer-test-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $work | Out-Null
Expand-Archive -LiteralPath $Archive -DestinationPath $work
$package = Join-Path $work 'EDPlanetaryFX-FINAL'
$installer = Join-Path $package 'Install-EDPlanetaryFX.ps1'
$game = Join-Path $work 'fake-game'
New-Item -ItemType Directory -Path $game | Out-Null
Set-Content -LiteralPath (Join-Path $game 'EliteDangerous64.exe') -Value 'test fixture; never executed' -Encoding ascii
$dll = Join-Path $game 'd3d11.dll'
$ini = Join-Path $game 'edworld.ini'
function Assert([bool]$Condition, [string]$Name) {
    if (!$Condition) { throw "FAIL: $Name" }
    Write-Output "ok: $Name"
}
function Expect-Failure([scriptblock]$Operation, [string]$Reason) {
    $caught = $false
    try { & $Operation } catch {
        if ($_.Exception.Message -notlike "*$Reason*") { throw }
        $caught = $true
    }
    Assert $caught "rejects $Reason"
}

$hashFile = Get-Content -LiteralPath "$Archive.sha256" -Raw
Assert ($hashFile.Trim().Split(' ')[0] -eq (Get-FileHash -LiteralPath $Archive).Hash) 'outer checksum'
$cleanBackup = Join-Path $work 'backup-clean'
& $installer -GameDirectory $game -BackupDirectory $cleanBackup -WhatIf
Assert (!(Test-Path -LiteralPath $dll) -and !(Test-Path -LiteralPath $cleanBackup)) 'WhatIf leaves the target untouched'
& $installer -GameDirectory $game -BackupDirectory $cleanBackup
Assert ((Get-FileHash -LiteralPath $dll).Hash -eq (Get-FileHash -LiteralPath (Join-Path $package 'd3d11.dll')).Hash) 'payload copied'
Assert (Test-Path -LiteralPath $ini -PathType Leaf) 'default settings copied'
& $installer -Action Rollback -GameDirectory $game -BackupDirectory $cleanBackup
Assert (!(Test-Path -LiteralPath $dll) -and !(Test-Path -LiteralPath $ini)) 'clean rollback removes files created by the installer'

Set-Content -LiteralPath $dll -Value 'previous graphics loader' -Encoding ascii
Set-Content -LiteralPath $ini -Value 'next = other.dll' -Encoding ascii
$original = (Get-FileHash -LiteralPath $dll).Hash
$custom = (Get-FileHash -LiteralPath $ini).Hash
$updateBackup = Join-Path $work 'backup-update'
Expect-Failure { & $installer -GameDirectory $game -BackupDirectory $updateBackup } 'd3d11.dll already exists'
& $installer -GameDirectory $game -BackupDirectory $updateBackup -ReplaceExisting
Assert ((Get-FileHash -LiteralPath $ini).Hash -eq $custom) 'existing settings and loader chain preserved'
& $installer -Action Rollback -GameDirectory $game -BackupDirectory $updateBackup
Assert ((Get-FileHash -LiteralPath $dll).Hash -eq $original) 'rollback restores original DLL bytes'
Assert ((Get-FileHash -LiteralPath $ini).Hash -eq $custom) 'rollback preserves user settings'

$tamperBackup = Join-Path $work 'backup-tamper'
& $installer -GameDirectory $game -BackupDirectory $tamperBackup -ReplaceExisting
Set-Content -LiteralPath $dll -Value 'another tool replaced the DLL after our install' -Encoding ascii
Expect-Failure { & $installer -Action Rollback -GameDirectory $game -BackupDirectory $tamperBackup } 'has changed since installation'
Add-Content -LiteralPath (Join-Path $package 'edworld.ini') -Value '# corrupted'
Expect-Failure { & $installer -GameDirectory $game -BackupDirectory (Join-Path $work 'backup-invalid') -ReplaceExisting } 'SHA-256 verification failed'
Write-Output 'Installer lifecycle tests passed.'
