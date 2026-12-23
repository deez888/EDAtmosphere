param(
    [Parameter(Mandatory)][string]$Setup,
    [Parameter(Mandatory)][string]$PreviousZip,
    [Parameter(Mandatory)][string]$WorkDirectory
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$work = Join-Path (Resolve-Path $WorkDirectory).Path ('exe-setup-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $work | Out-Null
$setupCopy = Join-Path $work (Split-Path -Leaf $Setup)
Copy-Item -LiteralPath $Setup -Destination $setupCopy
Add-Type -AssemblyName System.IO.Compression.FileSystem
$previous = [IO.Compression.ZipFile]::OpenRead((Resolve-Path $PreviousZip).Path)
try {
    $old = Join-Path $work 'previous.dll'
    $entry = $previous.GetEntry('EDPlanetaryFX-FINAL/d3d11.dll')
    if (!$entry) { $entry = $previous.GetEntry('EDAtmosphere-FINAL/d3d11.dll') }
    if (!$entry) { throw 'The previous release archive has no expected DLL entry.' }
    [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $old)
} finally { $previous.Dispose() }
$loaderSource = Join-Path $work 'fixture-loader.cs'
Set-Content -LiteralPath $loaderSource '[assembly: System.Reflection.AssemblyProduct("edloader")]' -Encoding ascii
$csc = Join-Path $env:SystemRoot 'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
$loader = Join-Path $work 'fixture-loader.dll'
& $csc /nologo /target:library /platform:x64 "/out:$loader" $loaderSource
if ($LASTEXITCODE) {throw 'Fixture compiler failed'}
$runner = Join-Path $work 'installer-test.exe'
& $csc /nologo /platform:x64 /codepage:65001 "/out:$runner" "/reference:$setupCopy" /reference:System.Windows.Forms.dll /reference:System.Drawing.dll (Join-Path $root 'test/installer_test.cs')
if ($LASTEXITCODE) {throw 'Test compiler failed'}
& $runner $work $old $loader
if ($LASTEXITCODE) {throw 'Installer tests failed'}
