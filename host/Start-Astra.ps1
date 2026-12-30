[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Iso,
    [switch]$NoDiscord,
    [switch]$ShowInputNames,
    [string]$SmokeTest
)
$ErrorActionPreference = 'Stop'
$isoPath = (Resolve-Path -LiteralPath $Iso).Path
if ([IO.Path]::GetExtension($isoPath) -ine '.iso') {throw 'Expected an ISO image.'}
$vbox = Join-Path $env:ProgramFiles 'Oracle\VirtualBox\VBoxManage.exe'
if (!(Test-Path -LiteralPath $vbox)) {throw 'VirtualBox is required.'}
$tag = [guid]::NewGuid().ToString('N')
$name = 'AstraShow-' + $tag.Substring(0,6)
$pipeName = "Astra-$tag"
$previous = $env:VBOX_USER_HOME
$env:VBOX_USER_HOME = Join-Path $env:LOCALAPPDATA 'AstraShow\VBox'
New-Item -ItemType Directory -Force -Path $env:VBOX_USER_HOME | Out-Null
function Invoke-AstraVBox {
    & $vbox @args
    if ($LASTEXITCODE) {throw "VBoxManage error $LASTEXITCODE"}
}
function Get-AstraInputs {
    try {
        $inputs = @(Get-PnpDevice -Class AudioEndpoint -PresentOnly -ErrorAction Stop |
            Where-Object { $_.InstanceId -like '*{0.0.1.*' -and $_.Status -eq 'OK' } |
            ForEach-Object { $_.FriendlyName })
        if (!$ShowInputNames) {return "Windows inputs: $($inputs.Count) (names hidden)"}
        $labels = foreach ($device in $inputs) {
            $label = ($device -replace '[^ -~]','').Trim()
            if ($label.Length) { $label } else { 'Input' }
        }
        if (!$inputs.Count) {return 'Windows inputs: none detected'}
        return ('Windows inputs: ' + ($labels -join ' / '))
    } catch {return 'Windows inputs: check Voice & Video on the host'}
}
$created = $false
$started = $false
$channel = $null
try {
    $mic = Get-AstraInputs
    Write-Host $mic
    Invoke-AstraVBox createvm --name $name --register --basefolder $env:VBOX_USER_HOME
    $created = $true
    Invoke-AstraVBox modifyvm $name --paravirtprovider minimal --graphicscontroller vboxvga --memory 3072 --firmware efi64 --boot1 dvd --boot2 none --boot3 none --boot4 none --nic1 none --audio-enabled on --audio-controller ac97 --audio-out on --audio-in off --usb-xhci on --keyboard usb --mouse ps2 --uart2 0x2F8 3 --uartmode2 server "\\.\pipe\$pipeName"
    Invoke-AstraVBox storagectl $name --name IDE --add ide
    Invoke-AstraVBox storageattach $name --storagectl IDE --port 0 --device 0 --type dvddrive --medium $isoPath
    $mode = if ($SmokeTest) {'headless'} else {'gui'}
    Invoke-AstraVBox startvm $name --type $mode
    $started = $true
    $channel = [IO.Pipes.NamedPipeClientStream]::new('.', $pipeName,[IO.Pipes.PipeDirection]::InOut,[IO.Pipes.PipeOptions]::Asynchronous)
    $channel.Connect(12000)
    if (!$SmokeTest -and !$NoDiscord -and !(Get-Process Discord -ErrorAction SilentlyContinue)) {
        try {Start-Process -FilePath 'discord://-/channels/@me' -WindowStyle Normal}
        catch {Write-Warning 'Open the official Discord app manually.'}
    }
    Write-Host "Share only the VirtualBox window $name. Select your USB mic in Discord."
    Write-Host 'The VM has no network or disk. Run mic or discord in Astra. Power off the VM when done.'
    $addressed = $false
    if ($SmokeTest) {
        Start-Sleep -Seconds 8
        Invoke-AstraVBox controlvm $name keyboardputstring discord
        Invoke-AstraVBox controlvm $name keyboardputscancode 1c 9c
    }
    $limit = [DateTime]::UtcNow.AddSeconds(12)
    $buf = New-Object byte[] 128
    $line = ''
    while ($channel.IsConnected) {
        $read = $channel.ReadAsync($buf,0,$buf.Length)
        while (!$read.Wait(1000)) {
            if ($SmokeTest -and [DateTime]::UtcNow -gt $limit) {throw 'No COM2 handshake'}
        }
        if (!$read.Result) {break}
        for ($i=0; $i -lt $read.Result; $i++) {
            if ($buf[$i] -ne 10) {
                if ($line.Length -lt 32) {$line += [char]$buf[$i]}
                continue
            }
            if ($line -ceq 'ASTRA-VOICE-1') {
                $state = if (Get-Process Discord -ErrorAction SilentlyContinue) {'running'} else {'closed'}
                $reply = "AST1Discord process: $state / $mic"
                $wire = [Text.Encoding]::ASCII.GetBytes($reply.Substring(0,[Math]::Min(224,$reply.Length)) + [char]10)
                $channel.Write($wire,0,$wire.Length)
                $channel.Flush()
                $addressed = $true
            }
            $line = ''
        }
        if ($SmokeTest -and $addressed) {break}
        if ($SmokeTest -and [DateTime]::UtcNow -gt $limit) {throw 'Unexpected COM2 data'}
    }
    if ($SmokeTest -and !$addressed) {throw 'Bridge disconnected'}
} finally {
    if ($channel) {$channel.Dispose()}
    if ($started -and $SmokeTest) {
        Start-Sleep -Seconds 2
        & $vbox controlvm $name screenshotpng $SmokeTest
        & $vbox controlvm $name poweroff
    }
    if ($created -and !(& $vbox list runningvms | Select-String -SimpleMatch $name)) {
        & $vbox unregistervm $name
        & $vbox closemedium dvd $isoPath
    }
    $env:VBOX_USER_HOME = $previous
}
