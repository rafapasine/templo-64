# Compila o TEMPLO-64 e gera templo64.img (disco bruto) + templo64.vmdk (para o VirtualBox).
# Se a imagem ja existir, os arquivos salvos dentro do OS sao preservados.
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$gcc = 'C:\msys64\ucrt64\bin'
$env:PATH = "$gcc;$env:PATH"
$out = Join-Path $root 'build'
New-Item -ItemType Directory -Force $out | Out-Null
Push-Location $root
try {
    function Invoke-Tool([string]$exe, [string[]]$a) { & $exe @a; if ($LASTEXITCODE) { throw "$exe falhou" } }

    Invoke-Tool as @('--64', '-o', 'build/boot.o', 'src/boot.s')
    Invoke-Tool objcopy @('-O', 'binary', '-j', '.text', 'build/boot.o', 'build/boot.bin')
    Invoke-Tool as @('--64', '-o', 'build/entry.o', 'src/entry.s')
    $objs = @('build/entry.o')
    $flags = '-std=gnu11 -O2 -ffreestanding -fno-stack-protector -fno-asynchronous-unwind-tables -fno-tree-loop-distribute-patterns -mno-red-zone -mno-stack-arg-probe -mfpmath=sse -msse2 -fexec-charset=ISO-8859-1 -fwrapv -fno-strict-aliasing -Wall -Wextra -Wno-misleading-indentation -Wno-implicit-fallthrough -Wno-pointer-sign'.Split(' ')
    foreach ($f in Get-ChildItem src -Filter *.c) {
        $o = "build/$($f.BaseName).o"
        Invoke-Tool gcc ($flags + @('-c', "src/$($f.Name)", '-o', $o))
        $objs += $o
    }
    Invoke-Tool ld (@('-m', 'i386pep', '-nostdlib', '--image-base', '0', '-T', 'src/kernel.ld', '-o', 'build/kernel.exe') + $objs)
    Invoke-Tool objcopy @('-O', 'binary', '-R', '.reloc', 'build/kernel.exe', 'build/kernel.bin')

    $boot = [IO.File]::ReadAllBytes("$out\boot.bin")
    $kern = [IO.File]::ReadAllBytes("$out\kernel.bin")
    if ($boot.Length -ne 4096) { throw "boot.bin com tamanho inesperado: $($boot.Length)" }
    if ($kern.Length -gt 480KB) { throw 'kernel maior que 480 KB' }

    $img = Join-Path $root 'templo64.img'
    $sys = New-Object byte[] (2047 * 512)          # area do sistema: setores 0-2046
    [Array]::Copy($boot, 0, $sys, 0, 4096)
    [Array]::Copy($kern, 0, $sys, 4096, $kern.Length)
    $new = -not (Test-Path $img)
    $fs = [IO.File]::Open($img, 'OpenOrCreate', 'ReadWrite', 'ReadWrite')
    try {
        if ($new) { $fs.SetLength(16MB) }
        $fs.Write($sys, 0, $sys.Length)
        if ($new) {                                # assinatura; 'N' = o OS formata no 1o boot
            $sig = New-Object byte[] 512
            [Text.Encoding]::ASCII.GetBytes('TEMPLO64FS').CopyTo($sig, 0); $sig[15] = [byte][char]'N'
            $fs.Write($sig, 0, 512)
        }
    } finally { $fs.Close() }

    $vmdk = Join-Path $root 'templo64.vmdk'
    if (-not (Test-Path $vmdk)) {
        $d = @'
# Disk DescriptorFile
version=1
CID=6464c64a
parentCID=ffffffff
createType="monolithicFlat"

# Extent description
RW 32768 FLAT "templo64.img" 0

# The disk Data Base
#DDB

ddb.virtualHWVersion = "4"
ddb.adapterType="ide"
ddb.geometry.cylinders="32"
ddb.geometry.heads="16"
ddb.geometry.sectors="63"
'@
        [IO.File]::WriteAllText($vmdk, $d.Replace("`r`n", "`n") + "`n", [Text.Encoding]::ASCII)
    }
    "OK: kernel de $([math]::Round($kern.Length/1KB)) KB -> $img"
} finally { Pop-Location }
