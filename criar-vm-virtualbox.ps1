# Cria a maquina virtual TEMPLO-64 no VirtualBox (sem placa de rede: o OS e offline).
# Nao mexe em nenhuma outra maquina. Se ela ja existir, so confere/religa o disco.
$ErrorActionPreference = 'Stop'
$vb = 'C:\Program Files\Oracle\VirtualBox\VBoxManage.exe'
$name = 'TEMPLO-64'
$disk = Join-Path $PSScriptRoot 'templo64.vmdk'
if (-not (Test-Path $disk)) { throw 'Rode compilar.ps1 primeiro.' }


function Invoke-VB { & $vb @args; if ($LASTEXITCODE) { throw "VBoxManage falhou: $args" } }
if ((& $vb list vms) -match "^`"$name`"") {
    # ja existe: so religa o disco desta pasta (util se a pasta mudou de lugar)
    $line = (& $vb showvminfo $name --machinereadable) -match '^"IDE-0-0"=' | Select-Object -First 1
    $old = ($line -replace '^"IDE-0-0"="(.*)"$', '$1').Replace('\\', '\')
    if ($old -ne $disk) {
        Invoke-VB storageattach $name --storagectl IDE --port 0 --device 0 --medium none
        if ($old -and $old -ne 'none') { Invoke-VB closemedium disk $old }
        Invoke-VB storageattach $name --storagectl IDE --port 0 --device 0 --type hdd --medium $disk
    }
    "A maquina $name ja existe e usa $disk"; return
}
Invoke-VB createvm --name $name --ostype Other_64 --register
Invoke-VB modifyvm $name --memory 128 --cpus 1 --firmware bios --ioapic on --rtc-use-utc off `
    --graphicscontroller vboxvga --vram 16 --mouse ps2 --keyboard ps2 `
    --audio-driver default --audio-enabled on --audio-out on --audio-in off --audio-controller sb16 `
    --nic1 none --usb-ohci off --usb-ehci off --boot1 disk --boot2 none --boot3 none --boot4 none
Invoke-VB storagectl $name --name IDE --add ide --controller PIIX4 --hostiocache on
Invoke-VB storageattach $name --storagectl IDE --port 0 --device 0 --type hdd --medium $disk
"Maquina $name criada."
