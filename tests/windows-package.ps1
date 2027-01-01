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

function Test-ReaderUpdate([string]$Path, [string]$Kind, [string]$Package, [switch]$Rollback) {
    $work = Join-Path $env:RUNNER_TEMP "DjVu update $Kind $Rollback"
    $originalHash = (Get-FileHash $Path).Hash
    $manifest = Join-Path (Split-Path $Path) 'package-files.txt'
    $originalManifest = (Get-FileHash $manifest).Hash
    New-Item -ItemType Directory -Path $work | Out-Null
    $helper = Join-Path $work 'ReaderUpdate.exe'
    Copy-Item (Join-Path (Split-Path $Path) 'ReaderUpdate.exe') $helper
    $payload = Join-Path $work (Split-Path $Package -Leaf)
    Copy-Item $Package $payload
    $personal = Join-Path (Split-Path $Path) 'personal.djvu'
    Copy-Item $book $personal
    $token = [guid]::NewGuid().ToString('N')
    $painted = [System.Threading.EventWaitHandle]::new($false, 'ManualReset', "Local\DjVuReaderProgress-$token")
    $proceed = [System.Threading.EventWaitHandle]::new($false, 'ManualReset', "Local\DjVuReaderProceed-$token")
    $stop = [System.Threading.EventWaitHandle]::new($false, 'ManualReset', "Local\DjVuReaderStop-$token")
    # Exercise both ways to abort before any files can be replaced.
    $probe = Start-Process $Path -ArgumentList ('"{0}"' -f $book) -PassThru
    try {
        $argsForProbe = '{0} {1} "{2}" "{3}" {4} --test' -f $probe.Id, $Kind, $payload, $Path, $token
        if ($Kind -eq 'zip') { $argsForProbe += ' --en' }
        $rejected = Start-Process $helper -WorkingDirectory $work -ArgumentList $argsForProbe -PassThru
        if (!$painted.WaitOne(15000)) { throw 'No progress window during rejection test' }
        if ($Kind -eq 'zip') {
            $probe.Kill()
            $probe.WaitForExit()
        } else {
            if (!$stop.Set()) { throw 'Cannot cancel the update' }
        }
        if (!$rejected.WaitForExit(5000) -or $rejected.ExitCode -ne 3 -or (Test-Path (Join-Path $work 'backup'))) {
            throw 'Missing authorization must abort the update'
        }
        $null = $painted.Reset()
        $null = $stop.Reset()
    } finally {
        if (!$probe.HasExited) { $probe.Kill(); $probe.WaitForExit() }
    }
    $reader = Start-Process $Path -ArgumentList ('"{0}"' -f $book) -PassThru
    try {
        for ($i = 0; $i -lt 60; $i++) {
            if ($reader.WaitForExit(250)) { throw "Early exit before update" }
            $reader.Refresh()
            if ($reader.MainWindowTitle -like '*book.djvu*') { break }
        }
        if ($reader.MainWindowTitle -notlike '*book.djvu*') { throw 'Reader window missing' }
        $arguments = '{0} {1} "{2}" "{3}" {4} --test' -f $reader.Id, $Kind, $payload, $Path, $token
        $arguments += ' --dark'
        if ($Kind -eq 'setup') { $arguments += ' --en' }
        $update = Start-Process $helper -WorkingDirectory $work -ArgumentList $arguments -PassThru
        if (!$painted.WaitOne(15000)) { throw "Helper did not signal readiness for $Kind" }
        $update.Refresh()
        if ($update.MainWindowHandle -eq [IntPtr]::Zero -or $update.WaitForExit(500) -or $reader.HasExited) {
            throw "Missing progress window while waiting for $Kind"
        }
        if (!$proceed.Set()) { throw "Cannot authorize update" }
        if ($update.WaitForExit(500) -or (Test-Path (Join-Path $work 'backup'))) {
            throw "Helper must wait for the reader to exit"
        }
    } finally {
        $painted.Dispose()
        $proceed.Dispose()
        $stop.Dispose()
        if (!$reader.HasExited) { $reader.Kill(); $reader.WaitForExit() }
    }
    if (!$update.WaitForExit(180000)) { throw "Update timed out for $Kind" }
    if ((Test-Path $payload) -or (Test-Path (Join-Path $work 'backup')) -or
        (Test-Path (Join-Path $work 'DjVu Reader'))) { throw 'Completed update left temporary files' }
    if ($Rollback) {
        if (Test-Path (Join-Path (Split-Path $Path) 'new-plugin')) { throw 'New plugin directory survived rollback' }
        if ((Get-FileHash $manifest).Hash -ne $originalManifest) { throw 'Manifest was not restored' }
        if ($update.ExitCode -ne 1 -or !(Test-Path (Join-Path (Split-Path $Path) 'started.flag'))) {
            throw 'The test reader must exit before signalling a first frame'
        }
        if ((Get-FileHash $Path).Hash -ne $originalHash) { throw 'Reader was not restored' }
        if ((Get-FileHash $personal).Hash -ne (Get-FileHash $book).Hash) { throw 'Unrelated file changed' }
        Remove-Item -LiteralPath $personal
        Test-ReaderLaunch $Path
        return
    }
    if ($update.ExitCode -ne 0) { throw "Update failed for $Kind ($($update.ExitCode))" }
    $restarted = Get-Process -Name DjVuReader | Where-Object { $_.Path -eq $Path }
    if (!$restarted) { throw "Reader did not restart for $Kind" }
    $restarted.Kill()
    $restarted.WaitForExit()
    if ((Get-FileHash $personal).Hash -ne (Get-FileHash $book).Hash) { throw 'Unrelated file changed' }
    Remove-Item -LiteralPath $personal
    Test-ReaderLaunch $Path
}
function Test-DocumentRegistration([bool]$Installed) {
    $id = 'OpenReader.DjVuReader.Document'
    $classes = 'HKCU:\Software\Classes'
    foreach ($extension in '.djv', '.djvu') {
        $keyPath = "$classes\$extension\OpenWithProgids"
        $registered = (Test-Path $keyPath) -and ((Get-Item $keyPath).GetValueNames() -contains $id)
        if ($registered -ne $Installed) { throw "Unexpected Open With registration for $extension" }
    }
    if ((Test-Path "$classes\$id") -ne $Installed) { throw 'Unexpected document registration' }
    if ($Installed) {
        $command = (Get-Item "$classes\$id\shell\open\command").GetValue('')
        if ($command -ne ('"{0}\DjVuReader.exe" "%1"' -f $target)) { throw "Invalid open command $command" }
    }
}
Test-ReaderLaunch $exe
Test-DocumentRegistration $false
Test-ReaderUpdate $exe 'zip' "release/DjVuReader-$version-Windows-x64.zip"
Test-ReaderUpdate $exe 'zip' "build/early-exit.zip" -Rollback
$target = Join-Path $env:RUNNER_TEMP 'DjVu Reader install test'
$uninstall = Join-Path $target 'Uninstall.exe'
$key = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\OpenReader.DjVuReader'
if ((Test-Path $target) -or (Test-Path $key)) { throw 'Expected a clean runner' }

# NSIS requires /D to be the last argument, without quotes even for spaces.
$setup = Start-Process $installer.FullName -ArgumentList "/S /D=$target" -PassThru -Wait
if ($setup.ExitCode -ne 0) { throw "Installation failed ($($setup.ExitCode))" }
try {
    Test-DocumentRegistration $true
    if ((Get-ItemProperty $key).DisplayVersion -ne $version) { throw 'Incorrect installed version' }
    Test-ReaderLaunch (Join-Path $target 'DjVuReader.exe')
    Test-ReaderUpdate (Join-Path $target 'DjVuReader.exe') 'setup' $installer.FullName
    Test-ReaderUpdate (Join-Path $target 'DjVuReader.exe') 'setup' "build/early-exit.exe" -Rollback
    if ((Get-ItemProperty $key).DisplayVersion -ne $version) { throw 'Incorrect restored version' }
    Remove-Item -LiteralPath (Join-Path $target 'started.flag')
} finally {
    $remove = Start-Process $uninstall -ArgumentList '/S' -Wait -PassThru
    if ($remove.ExitCode -ne 0) { throw "Uninstall failed ($($remove.ExitCode))" }
}
Test-DocumentRegistration $false
if ((Test-Path $target) -or (Test-Path $key)) { throw 'Uninstall left files or registry entries' }
