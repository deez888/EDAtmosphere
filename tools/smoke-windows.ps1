$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$stage = Join-Path $root ('build/native/smoke-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path (Join-Path $stage 'overlay') -Force | Out-Null
foreach ($file in 'build/native/test/edworld/test_app.exe','build/native/test/fake_next.dll','test/data/edsm_factions_shinrarta.json') {
    Copy-Item -LiteralPath (Join-Path $root $file) -Destination $stage
}
Copy-Item -LiteralPath (Join-Path $root 'build/native/edworld/edworld.dll') -Destination (Join-Path $stage 'd3d11.dll')
Copy-Item -LiteralPath (Join-Path $root 'build/native/test/test_foreign.dll') -Destination (Join-Path $stage 'overlay')
Push-Location -LiteralPath $stage
try {
    & .\test_app.exe
    if ($LASTEXITCODE) {throw "Smoke test failed ($LASTEXITCODE)"}
} finally {Pop-Location}

& (Join-Path $root 'build/native/test/settings_menu_test.exe')
if ($LASTEXITCODE) {throw "Settings menu render test failed ($LASTEXITCODE)"}
