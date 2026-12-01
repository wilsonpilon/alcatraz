param([string]$OpenMSX = "openmsx.exe")
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $root "out"
$work = Join-Path $out "game-test"
$msxtar = Join-Path $root "MSXgl\tools\build\msxtar\msxtar.exe"
$dos = Join-Path $root "MSXgl\tools\build\DOS"
foreach ($file in @("alcatraz.com", "ALCATRAZ.SC5", "ALCATRAZ.MUS", "OPENING.MUS")) {
    if (!(Test-Path (Join-Path $out $file))) { throw "Compile o projeto antes dos testes." }
}
New-Item -ItemType Directory -Force $work | Out-Null
Copy-Item (Join-Path $dos "MSXDOS2.SYS"), (Join-Path $dos "COMMAND2.COM") $work
Copy-Item (Join-Path $out "alcatraz.com"), (Join-Path $out "ALCATRAZ.SC5"),
    (Join-Path $out "ALCATRAZ.MUS"), (Join-Path $out "OPENING.MUS") $work
[IO.File]::WriteAllText((Join-Path $work "AUTOEXEC.BAT"), "ALCATRAZ`r`n", [Text.Encoding]::ASCII)
Push-Location $work
try {
    & $msxtar -cf audio.dsk --dos2 --size=720K MSXDOS2.SYS COMMAND2.COM AUTOEXEC.BAT `
        alcatraz.com ALCATRAZ.SC5 ALCATRAZ.MUS OPENING.MUS
    if ($LASTEXITCODE -ne 0) { throw "Falha ao criar disco de teste." }
} finally { Pop-Location }
$env:ALCATRAZ_GAME_CASE = "pt"
$env:ALCATRAZ_AUDIO_TEST = "1"
$log = Join-Path $work "pt.log"
if (Test-Path $log) { Remove-Item $log }
$arguments = @("-machine", "Panasonic_FS-A1WX", "-ext", "slotexpander", "-ext", "msxdos2",
    "-ext", "ram512k", "-diska", "`"$(Join-Path $work 'audio.dsk')`"",
    "-script", "`"$(Join-Path $PSScriptRoot 'game.tcl')`"")
$stdout = Join-Path $work "openmsx.stdout"
$stderr = Join-Path $work "openmsx.stderr"
$process = Start-Process $OpenMSX -ArgumentList $arguments -PassThru `
    -RedirectStandardOutput $stdout -RedirectStandardError $stderr
if (!$process.WaitForExit(120000)) {
    Stop-Process -Id $process.Id
    throw "openMSX excedeu o tempo no teste de audio."
}
if ($process.ExitCode -ne 0 -or !(Test-Path $log) -or
    (Get-Content $log -Raw).Trim() -ne "PASS") {
    if (Test-Path $stderr) { Get-Content $stderr -Tail 30 }
    if (Test-Path $stdout) { Get-Content $stdout -Tail 30 }
    throw "Teste de player PSG/FM falhou."
}
Write-Output "PSG/FM music stream and effects: PASS"
