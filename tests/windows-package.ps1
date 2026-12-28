$ErrorActionPreference = 'Stop'
$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
$version = (Get-Content build/version.txt -Raw).Trim()
$portable = Join-Path $env:RUNNER_TEMP 'DjVu Reader portable test'
Expand-Archive -LiteralPath "release/DjVuReader-$version-Windows-x64.zip" -DestinationPath $portable
$exe = Join-Path $portable 'DjVu Reader\DjVuReader.exe'
$installer = Get-Item "release/DjVuReader-$version-Windows-x64-Setup.exe"
foreach ($file in @((Get-Item $exe), $installer)) {
  $info = $file.VersionInfo
  if ($info.ProductName -ne 'DjVu Reader' -or $info.CompanyName -ne 'LeMarck' -or
      $info.ProductVersion -ne $version -or $info.FileVersion -ne "$version.0" -or
      $info.OriginalFilename -ne $file.Name) { throw "Invalid version info for $file" }
}
$book = Resolve-Path 'tests\book.djvu'

function Test-ReaderLaunch([string]$Path) {
    $tls = Start-Process -FilePath $Path -ArgumentList '--check-tls' -PassThru -Wait
    if ($tls.ExitCode -ne 0) { throw "TLS unavailable in $Path" }
    $app = Start-Process -FilePath $Path -ArgumentList ('"{0}"' -f $book) -PassThru
    try {
        for ($i = 0; $i -lt 60; $i++) {
            if ($app.WaitForExit(250)) { throw "Early exit ($($app.ExitCode))" }
            $app.Refresh()
            if ($app.MainWindowTitle -like '*book.djvu*') { return }
        }
        throw "Failed to open book with $Path"
    } finally {
        if (!$app.HasExited) { $app.Kill(); $app.WaitForExit() }
    }
}

function Test-ReaderUpdate([string]$Path, [string]$Kind, [string]$Package) {
    $work = Join-Path $env:RUNNER_TEMP "DjVu update $Kind"
    New-Item -ItemType Directory -Path $work | Out-Null
    $helper = Join-Path $work 'ReaderUpdate.exe'
    Copy-Item (Join-Path (Split-Path $Path) 'ReaderUpdate.exe') $helper
    $payload = Join-Path $work (Split-Path $Package -Leaf)
    Copy-Item $Package $payload
    $arguments = '0 {0} "{1}" "{2}" --test' -f $Kind, $payload, $Path
    $personal = Join-Path (Split-Path $Path) 'personal.djvu'
    Copy-Item $book $personal
    $update = Start-Process $helper -WorkingDirectory $work -ArgumentList $arguments -PassThru
    if (!$update.WaitForExit(180000)) { throw "Update timed out for $Kind" }
    if ($update.ExitCode -ne 0) { throw "Update failed for $Kind ($($update.ExitCode))" }
    $restarted = Get-Process -Name DjVuReader | Where-Object { $_.Path -eq $Path }
    if (!$restarted) { throw "Reader did not restart for $Kind" }
    $restarted.Kill()
    $restarted.WaitForExit()
    if ((Get-FileHash $personal).Hash -ne (Get-FileHash $book).Hash) { throw 'Unrelated file changed' }
    Remove-Item -LiteralPath $personal
    Test-ReaderLaunch $Path
}
Test-ReaderLaunch $exe
Test-ReaderUpdate $exe 'zip' "release/DjVuReader-$version-Windows-x64.zip"
$target = Join-Path $env:RUNNER_TEMP 'DjVu Reader install test'
$uninstall = Join-Path $target 'Uninstall.exe'
$key = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\OpenReader.DjVuReader'
if ((Test-Path $target) -or (Test-Path $key)) { throw 'Expected a clean runner' }

# NSIS requires /D to be the last argument, without quotes even for spaces.
$setup = Start-Process $installer.FullName -ArgumentList "/S /D=$target" -PassThru -Wait
if ($setup.ExitCode -ne 0) { throw "Installation failed ($($setup.ExitCode))" }
try {
    if ((Get-ItemProperty $key).DisplayVersion -ne $version) { throw 'Incorrect installed version' }
    Test-ReaderLaunch (Join-Path $target 'DjVuReader.exe')
    Test-ReaderUpdate (Join-Path $target 'DjVuReader.exe') 'setup' $installer.FullName
} finally {
    $remove = Start-Process $uninstall -ArgumentList '/S' -Wait -PassThru
    if ($remove.ExitCode -ne 0) { throw "Uninstall failed ($($remove.ExitCode))" }
}
if ((Test-Path $target) -or (Test-Path $key)) { throw 'Uninstall left files or registry entries' }
