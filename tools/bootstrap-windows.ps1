param([switch]$DownloadLLVM)
$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$common = Join-Path $root "edplugin_common"
$pin = (Get-Content -LiteralPath (Join-Path $root "edplugin_common.commit") -Raw).Trim()
if (!(Test-Path -LiteralPath $common)) {
    & git clone https://github.com/arturbac/edplugin_common.git $common
    if ($LASTEXITCODE -ne 0) { throw "Clone failed" }
    & git -C $common checkout --detach $pin
    if ($LASTEXITCODE -ne 0) { throw "Checkout failed" }
} else {
    $head = (& git -C $common rev-parse HEAD).Trim()
    if ($LASTEXITCODE -ne 0 -or $head -ne $pin) { throw "Existing edplugin_common is not at the pinned commit. Review it before changing it." }
}
if ($DownloadLLVM) {
    $tools = Join-Path $root "build/tools"
    $clang = Join-Path $tools "llvm/bin/clang-cl.exe"
    if (Test-Path -LiteralPath $clang) { Write-Output "LLVM already present: $clang"; exit 0 }
    $sevenZip = "C:/Program Files/7-Zip/7z.exe"
    if (!(Test-Path -LiteralPath $sevenZip)) { throw "7-Zip is required to extract LLVM locally." }
    New-Item -ItemType Directory -Force -Path $tools | Out-Null
    $installer = Join-Path $tools "LLVM-20.1.8-win64.exe"
    if (!(Test-Path -LiteralPath $installer)) {
        Invoke-WebRequest "https://github.com/llvm/llvm-project/releases/download/llvmorg-20.1.8/LLVM-20.1.8-win64.exe" -OutFile $installer
    }
    $hash = (Get-FileHash -LiteralPath $installer -Algorithm SHA256).Hash
    if ($hash -ne "3197846A2B19063687DD56E93E34CD941E3548D907F23A6131571321BDF9FE7B") { throw "LLVM checksum mismatch" }
    & $sevenZip x $installer ("-o" + (Join-Path $tools "llvm")) -y -bso0 -bsp0
    if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $clang)) { throw "LLVM extraction failed" }
}
