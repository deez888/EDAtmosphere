param([string]$BuildDirectory = "build/native", [string]$OutputDirectory = "dist")
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$output = Join-Path $root $OutputDirectory
$dll = Join-Path (Join-Path $root $BuildDirectory) 'edworld/edworld.dll'
if (!(Test-Path -LiteralPath $dll)) { throw "Build the project first: $dll" }
# A fresh staging folder keeps unrelated files out of repeated builds.
$stage = Join-Path (Join-Path $root 'build') ([guid]::NewGuid().ToString('N'))
$package = Join-Path $stage 'EDAtmosphere-Preview-3'
New-Item -ItemType Directory -Force -Path $package,$output | Out-Null
Copy-Item -LiteralPath $dll -Destination (Join-Path $package 'd3d11.dll')
foreach ($name in 'packaging/edworld.ini','README-RU.md','README-EN.md','START.html','LICENSE','NOTICE','media/licenses') {
    Copy-Item -LiteralPath (Join-Path $root $name) -Destination $package -Recurse
}
$hashes = foreach ($name in 'd3d11.dll','edworld.ini') {
    (Get-FileHash -LiteralPath (Join-Path $package $name)).Hash.ToLowerInvariant() + '  ' + $name
}
$hashes | Set-Content -LiteralPath (Join-Path $package 'SHA256SUMS.txt') -Encoding ascii
$archive = Join-Path $output 'EDAtmosphere-Preview-3-Windows.zip'
Compress-Archive -LiteralPath $package -DestinationPath $archive -Force
Write-Output $archive
