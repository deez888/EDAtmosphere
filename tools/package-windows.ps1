param([string]$BuildDirectory = 'build/native', [string]$OutputDirectory = 'dist')
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
function From-Root([string]$Path) {
    if ([IO.Path]::IsPathRooted($Path)) { $Path } else { Join-Path $root $Path }
}
$output = From-Root $OutputDirectory
$dll = Join-Path (From-Root $BuildDirectory) 'edworld/edworld.dll'
# Reject accidentally packaged debug paths and wrong-architecture DLLs.
$payload = [IO.File]::ReadAllBytes($dll)
if ($payload.Length -lt 256 -or [BitConverter]::ToUInt16($payload, 0) -ne 0x5a4d) { throw 'Expected a PE DLL.' }
$pe = [BitConverter]::ToInt32($payload, 60)
if ($pe -lt 64 -or $pe -gt $payload.Length - 6 -or
    [BitConverter]::ToUInt32($payload, $pe) -ne 0x00004550 -or
    [BitConverter]::ToUInt16($payload, $pe + 4) -ne 0x8664) { throw 'Expected a Windows x64 DLL.' }
$privatePath = '(?i)[a-z]:[\/](?:Users[\/]|Documents and Settings[\/])'
if ([Text.Encoding]::ASCII.GetString($payload) -match $privatePath -or
    [Text.Encoding]::Unicode.GetString($payload) -match $privatePath) {
    throw 'DLL contains an absolute user-profile path. Rebuild before packaging.'
}
$version = (Get-Content -LiteralPath (Join-Path $root 'VERSION') -Raw).Trim()
if ($version -notmatch '^\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+)?$') { throw 'Invalid VERSION' }
$files = [ordered]@{
    'd3d11.dll' = $dll
    'edworld.ini' = Join-Path $root 'packaging/edworld.ini'
    'Install-EDPlanetaryFX.ps1' = Join-Path $root 'packaging/Install-EDPlanetaryFX.ps1'
    'README-RU.md' = Join-Path $root 'README-RU.md'
    'README-EN.md' = Join-Path $root 'README-EN.md'
    'SETTINGS-RU.md' = Join-Path $root 'docs/SETTINGS-RU.md'
    'START.html' = Join-Path $root 'START.html'
    'LICENSE' = Join-Path $root 'LICENSE'
    'NOTICE' = Join-Path $root 'NOTICE'
    'VERSION' = Join-Path $root 'VERSION'
}
foreach ($license in @('assets-EDAssets-LICENSE.txt','edplugin_common-LICENSE','fonts-OFL.txt','imgui-LICENSE.txt',
                        'simple_enum-src-LICENSE','small_vectors-src-LICENSE','stralgo-src-LICENCE',
                        'stralgo-src-LICENSE-UNICODE','Unbounded-OFL.txt')) {
    $files["licenses/$license"] = Join-Path $root "media/licenses/$license"
}
New-Item -ItemType Directory -Force -Path $output | Out-Null
$name = "EDPlanetaryFX-$version-Windows-x64.zip"
$archive = Join-Path $output $name
$temp = Join-Path $output ('.' + [guid]::NewGuid().ToString('N') + '.zip')
$stamp = [DateTimeOffset]::new(2000,1,1,0,0,0,[TimeSpan]::Zero)
$prefix = 'EDPlanetaryFX-FINAL/'
$hashes = [ordered]@{}
try {
    $zip = [IO.Compression.ZipFile]::Open($temp, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($entryName in ($files.Keys | Sort-Object -CaseSensitive)) {
            if ($entryName -eq 'd3d11.dll') { $bytes = $payload } else { $bytes = [IO.File]::ReadAllBytes($files[$entryName]) }
            $hasher = [Security.Cryptography.SHA256]::Create()
            try { $hashes[$entryName] = [BitConverter]::ToString($hasher.ComputeHash($bytes)).Replace('-','').ToLowerInvariant() }
            finally { $hasher.Dispose() }
            $entry = $zip.CreateEntry($prefix + $entryName, [IO.Compression.CompressionLevel]::Optimal)
            $entry.LastWriteTime = $stamp
            $stream = $entry.Open()
            try { $stream.Write($bytes, 0, $bytes.Length) } finally { $stream.Dispose() }
        }
        $manifest = ($hashes.Keys | ForEach-Object { "$($hashes[$_])  $_" }) -join "`n"
        $entry = $zip.CreateEntry($prefix + 'SHA256SUMS.txt')
        $entry.LastWriteTime = $stamp
        $stream = $entry.Open()
        try {
            $bytes = [Text.Encoding]::ASCII.GetBytes($manifest + "`n")
            $stream.Write($bytes, 0, $bytes.Length)
        } finally { $stream.Dispose() }
    } finally { $zip.Dispose() }

    $zip = [IO.Compression.ZipFile]::OpenRead($temp)
    try {
        if ($zip.Entries.Count -ne $files.Count + 1) { throw 'Unexpected ZIP contents' }
        foreach ($entryName in $hashes.Keys) {
            $stream = $zip.GetEntry($prefix + $entryName).Open()
            try {
                if ((Get-FileHash -InputStream $stream).Hash -ne $hashes[$entryName]) { throw "Invalid entry $entryName" }
            } finally { $stream.Dispose() }
        }
    } finally { $zip.Dispose() }
    Move-Item -LiteralPath $temp -Destination $archive -Force
    "$( (Get-FileHash -LiteralPath $archive).Hash.ToLowerInvariant() )  $name" |
        Set-Content -LiteralPath "$archive.sha256" -Encoding ascii
    Get-Item -LiteralPath $archive | Select-Object -ExpandProperty FullName
} finally {
    if (Test-Path -LiteralPath $temp) { Remove-Item -LiteralPath $temp }
}
