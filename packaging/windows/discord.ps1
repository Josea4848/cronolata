# Plays with a pretend Discord and checks what reaches the player's profile, over a named pipe. tests/discord.py does the same on Linux, and more.
$ErrorActionPreference = 'Stop'
$env:GALLIUM_DRIVER = 'llvmpipe'; $env:Path = "$(& C:\msys64\usr\bin\cygpath.exe -w /ucrt64/bin 2>$null);$env:RUNNER_TEMP\msys64\ucrt64\bin;$env:Path"
$pipe = [System.IO.Pipes.NamedPipeServerStream]::new('discord-ipc-0', 'InOut', 1, 'Byte', 'Asynchronous')
$out = "$env:RUNNER_TEMP\discord"; New-Item -ItemType Directory -Force $out | Out-Null
Set-Content "$out\script.txt" "discord 123456789012345678`nnovo`ndiscord"
$game = Start-Process t\cronolata.exe -ArgumentList '--tamanho', '320', '180', '--teste', "$out\script.txt", '--saida', $out -PassThru; $null = $game.Handle  # without it, the exit code is lost
function Receive { $h = [byte[]]::new(8); $pipe.ReadExactly($h, 0, 8); $b = [byte[]]::new([BitConverter]::ToInt32($h, 4)); $pipe.ReadExactly($b, 0, $b.Length); [Text.Encoding]::UTF8.GetString($b) | ConvertFrom-Json }
function Send($json) { $b = [Text.Encoding]::UTF8.GetBytes($json); [byte[]]$f = [BitConverter]::GetBytes([int]1) + [BitConverter]::GetBytes([int]$b.Length) + $b; $pipe.Write($f, 0, $f.Length); $pipe.Flush() }
$pipe.WaitForConnection(); $hello = Receive
if ($hello.v -ne 1 -or $hello.client_id -ne '123456789012345678') { throw "Wrong greeting: $hello" }
foreach ($want in 'No menu', 'Estação Aurora, 2089') {
    Send '{"cmd":"DISPATCH","evt":"READY","data":{"v":1}}'  # the greeting's answer, then the first text's; the last one gets none, as the game closes right after it
    $m = Receive; $a = $m.args.activity; $ago = [DateTimeOffset]::UtcNow.ToUnixTimeSeconds() - $a.timestamps.start
    if ($m.cmd -ne 'SET_ACTIVITY' -or $a.details -cne $want -or $m.args.pid -ne $game.Id -or $ago -lt 0 -or $ago -gt 600) { throw "Wrong message: $($m | ConvertTo-Json -Depth 9)" }
    Write-Host "ok: $want"
}
if (-not $game.WaitForExit(60000)) { $game.Kill(); throw 'The game did not close' }; if ($game.ExitCode) { throw "The script failed: $($game.ExitCode)" }; Write-Host 'ok: closed'
