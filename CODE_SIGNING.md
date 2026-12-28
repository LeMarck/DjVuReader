# Code signing policy

## Обновление из приложения

Начиная с 1.1.3 приложение сверяет размер и SHA-256 загруженного пакета с метаданными официального релиза GitHub, полученными по HTTPS. Эта проверка опирается на доверие к GitHub и репозиторию. Она не удостоверяет личность издателя и не заменяет проверку свидетельств происхождения. Для независимой проверки перед установкой скачайте пакет в браузере и выполните команды ниже. Автоматический откат при любых ошибках установки или запуска не гарантируется.

The in-app updater checks size and SHA-256 against official GitHub release metadata over HTTPS. This trusts GitHub and the repository. It does not authenticate the publisher or verify build attestations. For separate verification, use a browser download and follow the steps below. Rollback is not guaranteed for all installer or launch failures.

[LeMarck](https://github.com/LeMarck) maintains the project, reviews contributions and approves publication. Official downloads are distributed through [GitHub Releases](https://github.com/LeMarck/DjVuReader/releases).

## Подписи сборок

- macOS использует локальную подпись ad hoc. У неё нет удостоверенного Apple издателя и нотариальной проверки.
- Windows EXE и установщик не имеют подписи Authenticode. Поле CompanyName в свойствах файла обозначает автора проекта.
- Для AppImage и DEB отдельная GPG-подпись не выпускается.

С версии 1.1.1 GitHub Actions формирует SHA-256 и свидетельство происхождения файлов (artifact attestation). Свидетельство связывает байты файла с репозиторием и процессом сборки. Оно не подтверждает отсутствие уязвимостей и не отменяет предупреждений ОС. Предыдущие релизы не имеют таких свидетельств.

## Проверка · Verification

Скачайте файл и `SHA256SUMS.txt` из одного релиза. Сравните результат с соответствующей строкой в списке. Подставьте имя загруженного файла.

Download a package and its checksum list from the same release. Compare the digest against the line for that file. Substitute the version and filename you downloaded.

```powershell
Get-FileHash .\DjVuReader-1.1.2-Windows-x64-Setup.exe -Algorithm SHA256
```

```sh
# macOS
shasum -a 256 DjVuReader-1.1.2-macOS-arm64.dmg
# Linux
sha256sum DjVuReader-1.1.2-x86_64.AppImage
```

С версии 1.1.2 GitHub Actions подтверждает происхождение пакетов при проверке в `main`. Если пакеты собраны в PR владельца, workflow сверяет дерево Git и контрольные суммы, а в описание релиза добавляет ссылку на исходную сборку. Если готовые файлы недоступны, сборку выполняет тот же workflow для тега. Поэтому при проверке сравнивайте SHA коммита, на который указывает тег, и путь workflow. В 1.1.1 сборка всегда выполнялась по тегу. Если [проверка GitHub CLI](https://cli.github.com/manual/gh_attestation_verify) не прошла, отложите установку и [сообщите о проблеме](SECURITY.md).

Since 1.1.2, release packages come from a verified main build or a fresh build of the tagged commit. Both use `desktop.yml`. When main reuses a matching owner PR build, the attestation covers the main validation run and the release notes link to the original build. Verify the signer and the commit behind the release tag. The source ref may be main or the version tag. If verification fails, stop and [report the issue](SECURITY.md).

```sh
repo=LeMarck/DjVuReader
tag=v1.1.2
commit=$(gh api "repos/$repo/commits/refs/tags/$tag" --jq .sha) &&
  gh attestation verify DjVuReader-1.1.2-macOS-arm64.dmg --repo "$repo" \
    --signer-workflow "$repo/.github/workflows/desktop.yml" --source-digest "$commit"
```

macOS builds are ad hoc signed without Apple Developer ID or notarization. Windows builds have no Authenticode signature. Linux packages have no detached GPG signature. GitHub attestations identify the build workflow. Only files published on the Releases page are official downloads.
