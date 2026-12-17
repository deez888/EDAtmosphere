# Restore immutable project dependencies without downloads.
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$deps = [ordered]@{
  edplugin_common = (Get-Content (Join-Path $root 'edplugin_common.commit') -Raw).Trim()
  simple_enum = 'e4d7eae8df7f8d27993b446ce4bb51e3d2a857dd'
  small_vectors = '768316b4050952988376cf216eddb93eaeeb697e'
  stralgo = 'b9ad0230efcb7f4450d4c5c2646ab7515c590f80'
}
foreach ($key in $deps.Keys) {
  $dest = if ($key -eq 'edplugin_common') { Join-Path $root $key } else { Join-Path $root "build/vendor/$key" }
  if (!(Test-Path -LiteralPath $dest)) {
    & git clone --quiet --no-checkout (Join-Path $root "vendor/$key.bundle") $dest
    if ($LASTEXITCODE) {throw "Cannot unpack $key"}
    & git -C $dest checkout --quiet --detach $deps[$key]
    if ($LASTEXITCODE) {throw "Missing commit in $key"}
    & git -C $dest remote remove origin
  }
  if (!(Test-Path -LiteralPath (Join-Path $dest '.git')) -or (& git -C $dest rev-parse HEAD) -ne $deps[$key]) {throw "Check the version in $dest"}
  Write-Output "$key OK"
}
New-Item -ItemType Directory -Force -Path (Join-Path $root 'build/native/cmake') | Out-Null
$src = Join-Path $root 'vendor/CPM_0.40.5.cmake'
if ((Get-FileHash -LiteralPath $src).Hash -ne 'C46B876AE3B9F994B4F05A4C15553E0485636862064F1FCC9D8B4F832086BC5D') {throw 'CPM checksum'}
Copy-Item -LiteralPath $src -Destination (Join-Path $root 'build/native/cmake') -Force
