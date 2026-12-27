# Code signing policy

[LeMarck](https://github.com/LeMarck) maintains the project, reviews contributions and approves publication. Official downloads are distributed through [GitHub Releases](https://github.com/LeMarck/DjVuReader/releases).

## Подписи сборок

- macOS использует локальную подпись ad hoc. У неё нет удостоверенного Apple издателя и нотариальной проверки.
- Windows EXE и установщик не имеют подписи Authenticode. Поле CompanyName в свойствах файла обозначает автора проекта.
- Для AppImage и DEB отдельная GPG-подпись не выпускается.

Для выпусков через новый процесс с версии 1.1.1 GitHub Actions формирует SHA-256 и свидетельство происхождения файлов (artifact attestation). Свидетельство связывает байты файла с репозиторием и процессом сборки. Оно не подтверждает отсутствие уязвимостей и не отменяет предупреждений ОС. Предыдущие релизы не имеют таких свидетельств.

## Проверка · Verification

Скачайте файл и `SHA256SUMS.txt` из одного релиза. Сравните результат с соответствующей строкой в списке. Подставьте имя загруженного файла.

Download a package and its checksum list from the same release. Compare the digest against the line for that file. Substitute the version and filename you downloaded.

```powershell
Get-FileHash .\DjVuReader-1.1.1-Windows-x64-Setup.exe -Algorithm SHA256
```

```sh
# macOS
shasum -a 256 DjVuReader-1.1.1-macOS-arm64.dmg
# Linux
sha256sum DjVuReader-1.1.1-x86_64.AppImage
```

Для проверки происхождения используйте [GitHub CLI](https://cli.github.com/manual/gh_attestation_verify). Проверьте репозиторий, workflow и тег версии. Если проверка не прошла, отложите установку и [сообщите о проблеме](SECURITY.md).

For releases produced by the new workflow, verify the GitHub provenance and tag as well. If verification fails, stop and [report the issue](SECURITY.md).

```sh
gh attestation verify DjVuReader-1.1.1-macOS-arm64.dmg --repo LeMarck/DjVuReader --signer-workflow LeMarck/DjVuReader/.github/workflows/desktop.yml --source-ref refs/tags/v1.1.1
```

macOS builds are ad hoc signed without Apple Developer ID or notarization. Windows builds have no Authenticode signature. Linux packages have no detached GPG signature. GitHub attestations identify the build workflow, not an OS-verified publisher. Only tagged releases receive attestations. Branch builds are temporary test artifacts.
