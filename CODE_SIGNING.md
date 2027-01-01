# Code signing policy

## Обновление из приложения

Встроенный установщик сверяет размер и SHA-256 загруженного пакета с метаданными официального релиза GitHub. Из имён и SHA-256 всех файлов релиза, кроме самого `SHA256SUMS.txt`, он воссоздаёт этот список в порядке имён файлов. Затем через GitHub API проверяет коммит тега и успешный запуск `release.yml` при отправке этого тега. В нём должно быть успешное задание `receipt` с именем `verified vX.Y.Z <sha256>`, где `<sha256>` — SHA-256 воссозданного списка.

Свидетельства Sigstore проверяет [процесс выпуска](RELEASING.md#подтверждение-происхождения-пакетов) с помощью `gh attestation verify`. Читалка доверяет ответам GitHub API по HTTPS и процессу выпуска в репозитории. Она не проверяет подписи Sigstore локально и не удостоверяет личность издателя. Если проверка не удалась, установка останавливается. Для независимой проверки выполните команды ниже. Если происхождение пакета подтвердить не удалось, отложите установку.

The built-in installer compares the downloaded package’s size and SHA-256 with GitHub release metadata. It reconstructs `SHA256SUMS.txt` from the names and digests of the release assets, excluding the list itself. It uses the GitHub API to resolve the tag to a commit and find a successful `release.yml` run triggered by a push of that tag for that commit. The run must contain a successful `receipt` job named `verified vX.Y.Z <sha256>`, where `<sha256>` is the SHA-256 of the reconstructed list.

The release workflow verifies Sigstore attestations with `gh attestation verify`. The app trusts the GitHub API over HTTPS and the repository’s release workflow. It does not verify Sigstore signatures locally or authenticate the publisher. Verification failure stops installation. Use the commands below for independent verification. Postpone installation if you cannot confirm the package’s origin.

Проверку и восстановление выполняет установленная версия читалки. При обновлении с v1.1.12 новые механизмы станут доступны со следующего обновления.

The installed version handles verification and recovery. When upgrading from v1.1.12, these new checks and recovery features apply to subsequent updates.

## Восстановление после обновления · Recovery

- **macOS и AppImage.** Читалка меняет местами старую и новую копии приложения. Если новый процесс не запустился или завершился до подтверждения первого кадра, читалка пытается вернуть исходную копию. Перед обратной заменой она проверяет, что обе копии остались на своих местах.
- **Windows.** После выхода читалки установку и восстановление выполняет `ReaderUpdate.exe`. При сбое установки или раннем завершении читалки помощник пытается восстановить файлы из резервной копии по списку пакета. Для установленной версии он также восстанавливает `Uninstall.exe` и значение `DisplayVersion`. Остальные изменения системы могут сохраниться.
- **Debian.** Установкой DEB управляет системный менеджер пакетов. Читалка проверяет запуск, но автоматический откат DEB не выполняет.

Если за 30 секунд читалка не подтвердила запуск и завершение процесса установить не удалось, установщик сохраняет доступную резервную копию и оставляет файлы на месте. Проверьте состояние приложения перед следующей попыткой.

On macOS and for AppImage, the reader swaps the two copies and attempts to swap them back if the new process fails to start or exits before confirming its first frame. On Windows, `ReaderUpdate.exe` handles installation after the reader exits. It attempts to restore managed files from backup on installation failure or early exit. For Setup installations it also restores `Uninstall.exe` and `DisplayVersion`. Other system changes may remain. Debian’s package manager handles DEB installation without automatic rollback by the reader. If startup remains unconfirmed after 30 seconds and the process may still be running, the updater preserves any backup and leaves the files in place. Check the app before retrying.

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
