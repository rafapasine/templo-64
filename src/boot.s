# TEMPLO-64 - carregador de boot (BIOS)
# Setor 0: estagio 1 | setores 1-7: estagio 2 | setor 8 em diante: kernel
# Real mode -> VBE 800x600 -> modo protegido -> long mode (64 bits, ring 0)

.set BASE,  0x7C00
.set INFO,  0x9400          # estrutura BootInfo lida pelo kernel
.set VBEI,  0x9000
.set MODI,  0x9200
.set KSEG,  0x1000          # kernel carregado provisoriamente em 0x10000
.set CHUNKS, 15             # 15 x 32KB = 480KB no maximo

.text
.code16
.globl start
start:
    jmp real
    .org 0x5A               # espaco que algumas BIOS sobrescrevem (BPB)
real:
    cli
    xorw %ax, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %ss
    movw $0x7C00, %sp
    sti
    cld
    ljmp $0, $(1f - start + BASE)
1:
    movb %dl, INFO
    movb $0x41, %ah
    movw $0x55AA, %bx
    int $0x13
    jc fail
    movb INFO, %dl
    movw $(dap - start + BASE), %si
    movb $0x42, %ah
    int $0x13
    jc fail
    jmp stage2

fail:
    movw $(msg - start + BASE), %si
2:  lodsb
    testb %al, %al
    jz 3f
    movb $0x0E, %ah
    movw $7, %bx
    int $0x10
    jmp 2b
3:  hlt
    jmp 3b

msg: .asciz "?DEVICE NOT PRESENT  ERROR"
    .balign 4
dap:
    .byte 16, 0
dap_n:   .word 7
dap_off: .word 0x7E00
dap_seg: .word 0
dap_lba: .long 1, 0

    .org 446                # tabela de particoes (1 particao ativa)
    .byte 0x80, 0, 2, 0, 0x7F, 0xFE, 0xFF, 0xFF
    .long 1, 32767
    .org 510
    .word 0xAA55

# ---------------------------------------------------------------- estagio 2
stage2:
    # carrega o kernel em blocos de 64 setores
    movw $64, (dap_n - start + BASE)
    movw $0,  (dap_off - start + BASE)
    movw $KSEG, (dap_seg - start + BASE)
    movl $8,  (dap_lba - start + BASE)
    movw $CHUNKS, %cx
4:  pushw %cx
    movb INFO, %dl
    movw $(dap - start + BASE), %si
    movb $0x42, %ah
    int $0x13
    popw %cx
    jc fail
    addw $0x800, (dap_seg - start + BASE)
    addl $64, (dap_lba - start + BASE)
    loop 4b

    # linha A20
    movw $0x2401, %ax
    int $0x15
    inb $0x92, %al
    orb $2, %al
    andb $0xFE, %al
    outb %al, $0x92

    # memoria total (KB)
    movl $16384, INFO+24
    movw $0xE801, %ax
    xorw %cx, %cx
    xorw %dx, %dx
    int $0x15
    jc 5f
    movzwl %ax, %eax
    movzwl %bx, %ebx
    shll $6, %ebx
    addl %ebx, %eax
    addl $1024, %eax
    movl %eax, INFO+24
5:
    # procura um modo de video VBE
    xorw %ax, %ax
    movw %ax, %es
    movl $0x32454256, VBEI  # "VBE2"
    movw $VBEI, %di
    movw $0x4F00, %ax
    int $0x10
    cmpw $0x004F, %ax
    jne nomode
    movw $(prefs - start + BASE), %bp
nextpref:
    cmpw $0, (%bp)
    je nomode
    movw VBEI+16, %ax
    movw %ax, %fs
    movw VBEI+14, %si
nextmode:
    movw %fs:(%si), %cx
    addw $2, %si
    cmpw $0xFFFF, %cx
    je 6f
    movw $0, MODI
    pushaw
    pushw %fs
    movw $0x4F01, %ax
    movw $MODI, %di
    int $0x10
    popw %fs
    popaw
    testb $0x80, MODI       # tem framebuffer linear?
    jz nextmode
    cmpb $6, MODI+0x1B      # cor direta
    jne nextmode
    movw MODI+0x12, %ax
    cmpw 0(%bp), %ax
    jne nextmode
    movw MODI+0x14, %ax
    cmpw 2(%bp), %ax
    jne nextmode
    movb MODI+0x19, %al
    cmpb 4(%bp), %al
    jne nextmode
    pushaw
    pushw %fs
    movw %cx, %bx
    orw $0x4000, %bx
    movw $0x4F02, %ax
    int $0x10
    movw %ax, MODI+0xF0
    popw %fs
    popaw
    cmpw $0x004F, MODI+0xF0
    jne nextmode
    movl MODI+0x28, %eax
    movl %eax, INFO+4
    movzwl MODI+0x10, %eax
    movl %eax, INFO+8
    movzwl MODI+0x12, %eax
    movl %eax, INFO+12
    movzwl MODI+0x14, %eax
    movl %eax, INFO+16
    movzbl MODI+0x19, %eax
    movl %eax, INFO+20
    jmp gopm
6:  addw $6, %bp
    jmp nextpref

nomode:                     # reserva: VGA 320x200x256
    movw $0x0013, %ax
    int $0x10
    movl $0xA0000, INFO+4
    movl $320, INFO+8
    movl $320, INFO+12
    movl $200, INFO+16
    movl $8, INFO+20

gopm:
    cli
    lgdtl (gdtr - start + BASE)
    movl %cr0, %eax
    orl $1, %eax
    movl %eax, %cr0
    ljmpl $0x08, $(pm - start + BASE)

    .balign 4
prefs:
    .word 800, 600, 32
    .word 800, 600, 24
    .word 1024, 768, 32
    .word 1024, 768, 24
    .word 640, 480, 32
    .word 640, 480, 24
    .word 0
    .balign 8
gdt:
    .quad 0
    .quad 0x00CF9A000000FFFF    # 0x08 codigo 32
    .quad 0x00CF92000000FFFF    # 0x10 dados
    .quad 0x00AF9A000000FFFF    # 0x18 codigo 64
gdtr:
    .word 31
    .long gdt - start + BASE

.code32
pm:
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %ss
    movw %ax, %fs
    movw %ax, %gs
    movl $0x7C00, %esp
    cld
    movl $0x10000, %esi         # kernel -> 1MB
    movl $0x100000, %edi
    movl $(CHUNKS * 8192), %ecx
    rep movsl

    # paginacao identidade dos primeiros 4GB (paginas de 2MB)
    movl $0x1000, %edi
    xorl %eax, %eax
    movl $(6 * 1024), %ecx
    rep stosl
    movl $0x2003, 0x1000
    movl $0x3003, 0x2000
    movl $0x4003, 0x2008
    movl $0x5003, 0x2010
    movl $0x6003, 0x2018
    movl $0x3000, %edi
    movl $0x83, %eax
    movl $2048, %ecx
7:  movl %eax, (%edi)
    addl $0x200000, %eax
    addl $8, %edi
    loop 7b

    movl %cr4, %eax
    orl $0x620, %eax            # PAE + SSE
    movl %eax, %cr4
    movl $0x1000, %eax
    movl %eax, %cr3
    movl $0xC0000080, %ecx
    rdmsr
    orl $0x100, %eax            # long mode
    wrmsr
    movl %cr0, %eax
    andl $0xFFFFFFF3, %eax      # EM=0 TS=0
    orl $0x80000022, %eax       # PG + NE + MP
    movl %eax, %cr0
    ljmp $0x18, $(lm - start + BASE)

.code64
lm:
    movl $0x100000, %eax
    jmp *%rax

    .org 4096
