# Walks through the installer as a person would, taking a picture of each page, opens the installed game and removes it.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
New-Item -ItemType Directory -Force shots | Out-Null
function Shot($name) {
    $b = [System.Windows.Forms.SystemInformation]::VirtualScreen; $i = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($i); $g.CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size); $i.Save("$PWD\shots\$name.png"); $g.Dispose(); $i.Dispose()
}
function Need($ok, $what) { if (-not $ok) { Shot 'failure'; throw "Missing: $what" }; Write-Host "ok: $what" }
$app = "$env:ProgramFiles\Cronolata"; $menu = "$env:ProgramData\Microsoft\Windows\Start Menu\Programs\Cronolata.lnk"; $desk = "$env:PUBLIC\Desktop\Cronolata.lnk"
$keys = New-Object -ComObject WScript.Shell

# One pass in Portuguese with the pictures, accepting what comes filled in
Start-Process out\Cronolata-Setup.exe -ArgumentList '/LANG=ptbr'; Start-Sleep 6
foreach ($page in 'pt-1-welcome', 'pt-2-folder', 'pt-3-shortcut', 'pt-4-ready') { [void]$keys.AppActivate('Cronolata'); Start-Sleep 1; Shot $page; [System.Windows.Forms.SendKeys]::SendWait('{ENTER}'); Start-Sleep 1 }
for ($i = 0; $i -lt 60 -and -not (Test-Path "$app\unins000.exe"); $i++) { Start-Sleep 1 }; Start-Sleep 4; Shot 'pt-5-finished'
Need (Test-Path "$app\cronolata.exe") 'the game in Program Files'; Need (Test-Path $menu) 'the Start menu shortcut'; Need (Test-Path $desk) 'the desktop shortcut'
Get-Process | Where-Object { $_.ProcessName -like 'Cronolata-Setup*' } | Stop-Process -Force; Start-Sleep 1

# The installed game, in a window
Copy-Item t\opengl32.dll $app; $env:GALLIUM_DRIVER = 'llvmpipe'; $env:Path = "$(& C:\msys64\usr\bin\cygpath.exe -w /ucrt64/bin 2>$null);$env:RUNNER_TEMP\msys64\ucrt64\bin;$env:Path"
$p = Start-Process "$app\cronolata.exe" -ArgumentList '--janela', '--tamanho', '960', '540' -PassThru; Start-Sleep 45; Need (-not $p.HasExited) 'the installed game running'; Shot 'game-menu'
[void]$keys.AppActivate($p.Id); Start-Sleep 1; [void]$p.CloseMainWindow(); if (-not $p.WaitForExit(30000)) { $p.Kill() }; Need ($p.ExitCode -eq 0) 'the game closing cleanly'; Need (Test-Path "$env:APPDATA\cronolata\config.txt") 'the settings in the user folder'
Remove-Item "$app\opengl32.dll"

# Removing, and then installing in English in another folder without the desktop shortcut
Start-Process "$app\unins000.exe" -ArgumentList '/VERYSILENT' -Wait; Start-Sleep 3
Need (-not (Test-Path "$app\cronolata.exe")) 'nothing left in the folder'; Need (-not (Test-Path $desk)) 'nothing left on the desktop'
$other = "$env:SystemDrive\Jogos de João\Cronolata"
Start-Process out\Cronolata-Setup.exe -ArgumentList '/VERYSILENT', '/LANG=en', '/TASKS=""', "/DIR=`"$other`"" -Wait
Need (Test-Path "$other\cronolata.exe") 'the game in a chosen folder'; Need (-not (Test-Path $desk)) 'no desktop shortcut when it is not wanted'
Start-Process "$other\unins000.exe" -ArgumentList '/VERYSILENT' -Wait
Start-Process out\Cronolata-Setup.exe -ArgumentList '/LANG=en'; Start-Sleep 6; [void]$keys.AppActivate('Cronolata'); Shot 'en-1-welcome'; [System.Windows.Forms.SendKeys]::SendWait('{ENTER}'); Start-Sleep 1; Shot 'en-2-folder'
Get-Process | Where-Object { $_.ProcessName -like 'Cronolata-Setup*' } | Stop-Process -Force
