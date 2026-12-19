# Preview 7 · Проверка файлов / Verify files

Возьмите ZIP и файл .sha256 из [Preview 7](https://github.com/deez888/EDAtmosphere/releases/tag/preview-7) и сравните контрольную сумму ZIP. Download both files from Preview 7 and compare the checksum before installing.

```powershell
Get-FileHash .\EDAtmosphere-Preview-7-Windows.zip -Algorithm SHA256
```

## Preview 6 · Архив / Previous version

Скачайте ZIP и его .sha256 из [Preview 6](https://github.com/deez888/EDAtmosphere/releases/tag/preview-6) и сравните контрольную сумму ZIP. Download both files from Preview 6 and compare the checksum before installing.

```powershell
Get-FileHash .\EDAtmosphere-Preview-6-Windows.zip -Algorithm SHA256
```

## Preview 5 · Архив / Previous version

Архивы Preview 4 и 5 сохранили исходные имена и контрольные суммы. Для Preview 5 скачайте ZIP и файл .sha256 из [одного релиза](https://github.com/deez888/EDAtmosphere/releases/tag/preview-5). В PowerShell из папки загрузки выполните команды ниже. При несовпадении не устанавливайте архив. Проверка файлов предыдущей версии приведена отдельно.

Download both Preview 5 assets into the same folder and run the following in PowerShell. Stop if the checksum differs. The DLL has no Windows Authenticode signature.

```powershell
$zip = 'EDPlanetary-Effects-Preview-5-Windows.zip'
$expected = (Get-Content "$zip.sha256" -Raw -ErrorAction Stop).Split(' ')[0]
if ($expected -notmatch '^[a-f0-9]{64}$' -or (Get-FileHash $zip -Algorithm SHA256 -ErrorAction Stop).Hash -ne $expected) { throw 'Checksum mismatch' }
'OK'
```

## Preview 4 · Архив / Previous version

Откройте PowerShell в папке с ZIP. Проверьте файлы до установки. При несовпадении SHA-256 не запускайте игру с этой DLL.

Open PowerShell in the download folder. Check the files before installation. If either SHA-256 differs, do not load the DLL.

```powershell
Get-FileHash .\EDPlanetary-Effects-Preview-4-Windows.zip -Algorithm SHA256
Get-FileHash .\EDPlanetary-Effects-Preview-4\d3d11.dll -Algorithm SHA256
```

| File | SHA-256 |
|---|---|
| ZIP | `da66182c2b6c254e51d84c83d4c8f02acef054fc4a68630c7a565817edbed997` |
| d3d11.dll | `c1be5d6f58b528336f7b89a557fa6d253ad527851fdd2b904b8bd1ca2838d5c3` |

### GitHub CLI · Preview 4 only

[GitHub Actions](https://github.com/deez888/EDAtmosphere/actions/runs/50300528705) сверил оба файла с локальной сборкой и подписал результат. DLL Preview 4 поставляется без подписи Windows Authenticode. Проверка подтверждает совпадение байтов. Сборка выполнялась локально.

GitHub Actions signed a statement that both files match the locally tested distribution. The workflow verified existing bytes. It did not build the binaries. The Preview 4 DLL has no Windows Authenticode signature.

```powershell
$repo = 'deez888/EDAtmosphere'
$type = "https://github.com/$repo/attestations/release-integrity/v1"
foreach ($file in '.\EDPlanetary-Effects-Preview-4-Windows.zip', '.\EDPlanetary-Effects-Preview-4\d3d11.dll') {
    gh attestation verify $file --repo $repo --predicate-type $type --signer-workflow "$repo/.github/workflows/verify-preview.yml"
    if ($LASTEXITCODE) { throw "Verification failed for $file" }
}
```

[GitHub CLI manual](https://cli.github.com/manual/gh_attestation_verify) · [Verification workflow](../.github/workflows/verify-preview.yml)
