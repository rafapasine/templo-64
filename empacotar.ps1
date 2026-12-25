# Gera os arquivos de download do site a partir do ultimo compilar.ps1:
#   site/public/download/templo-64.ova  (VirtualBox: Arquivo > Importar Appliance)
#   site/public/download/templo-64.zip  (imagem de disco, para QEMU e outros)
# Usa so a area do sistema da imagem: arquivos salvos dentro do seu OS nunca entram no pacote.
$ErrorActionPreference = 'Stop'
$vb = 'C:\Program Files\Oracle\VirtualBox\VBoxManage.exe'
$src = Join-Path $PSScriptRoot 'templo64.img'
if (-not (Test-Path $src)) { throw 'Rode compilar.ps1 primeiro.' }
$dist = Join-Path $PSScriptRoot 'build\pacote'
$pub = Join-Path $PSScriptRoot 'site\public\download'
New-Item -ItemType Directory -Force $dist, $pub | Out-Null
function Invoke-VB { & $vb @args | Out-Null; if ($LASTEXITCODE) { throw "VBoxManage falhou: $args" } }

# disco novo: sistema + assinatura 'N' (o OS formata no primeiro boot)
$sys = New-Object byte[] (2048 * 512)
$in = [IO.File]::Open($src, 'Open', 'Read', 'ReadWrite')
try { $n = 0; while ($n -lt 2047 * 512) { $r = $in.Read($sys, $n, 2047 * 512 - $n); if ($r -le 0) { throw 'imagem incompleta' }; $n += $r } } finally { $in.Close() }
[Text.Encoding]::ASCII.GetBytes('TEMPLO64FS').CopyTo($sys, 2047 * 512); $sys[2047 * 512 + 15] = [byte][char]'N'
$img = Join-Path $dist 'templo64.img'
$out = [IO.File]::Create($img)
try { $out.SetLength(16MB); $out.Write($sys, 0, $sys.Length) } finally { $out.Close() }

# zip
@'
TEMPLO-64
=========
templo64.img e um disco completo, com boot por BIOS (modo Legacy).

QEMU:
  qemu-system-x86_64 -drive file=templo64.img,format=raw

VirtualBox: e mais facil baixar o arquivo .ova no site.

No OS: F1 abre o menu, F2 a ajuda, ESC sai.
'@ | Out-File -Encoding ascii (Join-Path $dist 'LEIA-ME.txt')
Compress-Archive -Force -Path $img, (Join-Path $dist 'LEIA-ME.txt') -DestinationPath (Join-Path $pub 'templo-64.zip')

# ova: cria uma maquina temporaria, exporta e apaga so ela
$tmp = 'templo64-pacote-temp'
$vdi = Join-Path $dist 'templo64.vdi'
$ova = Join-Path $pub 'templo-64.ova'
Remove-Item $vdi, $ova -ErrorAction SilentlyContinue
Invoke-VB convertfromraw $img $vdi --format VDI
Invoke-VB createvm --name $tmp --ostype Other_64 --basefolder $dist --register
try {
    Invoke-VB modifyvm $tmp --memory 128 --cpus 1 --firmware bios --ioapic on --rtc-use-utc off `
        --graphicscontroller vboxvga --vram 16 --mouse ps2 --keyboard ps2 `
        --audio-driver default --audio-enabled on --audio-out on --audio-in off --audio-controller sb16 `
        --nic1 none --usb-ohci off --usb-ehci off --boot1 disk --boot2 none --boot3 none --boot4 none
    Invoke-VB storagectl $tmp --name IDE --add ide --controller PIIX4 --hostiocache on
    Invoke-VB storageattach $tmp --storagectl IDE --port 0 --device 0 --type hdd --medium $vdi
    Invoke-VB export $tmp --output $ova --options 'manifest,nomacs' --vsys 0 --vmname 'TEMPLO-64' --product 'TEMPLO-64'
} finally { & $vb unregistervm $tmp --delete-all | Out-Null }
Get-ChildItem $pub | ForEach-Object { "{0}  {1:N0} KB  SHA-256 {2}" -f $_.Name, ($_.Length / 1KB), (Get-FileHash $_.FullName).Hash.ToLower() }
# dados mostrados na pagina
$info = [ordered]@{}
foreach ($f in Get-ChildItem $pub -Include *.ova, *.zip -Recurse) { $info[$f.Name] = [ordered]@{ bytes = $f.Length; sha256 = (Get-FileHash $f.FullName).Hash.ToLower() } }
[IO.File]::WriteAllText((Join-Path $pub 'info.json'), ($info | ConvertTo-Json))