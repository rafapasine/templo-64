# Entrada do kernel (64 bits), interrupcoes e setjmp/longjmp
.section .entry,"x"
.globl _start
_start:
    leaq __bss_start(%rip), %rdi
    leaq __bss_end(%rip), %rcx
    subq %rdi, %rcx
    xorl %eax, %eax
    cld
    rep stosb
    leaq stack_top(%rip), %rsp
    andq $-16, %rsp
    fninit
    subq $32, %rsp
    call kmain
1:  hlt
    jmp 1b

.text
.macro ISR n
isr\n:
    .if (\n != 8) && (\n != 10) && (\n != 11) && (\n != 12) && (\n != 13) && (\n != 14) && (\n != 17) && (\n != 21)
    pushq $0
    .endif
    pushq $\n
    jmp isr_common
.endm

.altmacro
.macro ISRX n
    ISR \n
.endm
.set i, 0
.rept 48
    ISRX %i
    .set i, i+1
.endr

isr_common:
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rsi
    pushq %rdi
    pushq %rbp
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    movq 120(%rsp), %rcx        # vetor
    leaq 120(%rsp), %rdx        # quadro: vetor, erro, rip, cs, flags, rsp, ss
    movq %rsp, %rbx
    subq $512, %rsp
    andq $-16, %rsp
    fxsave (%rsp)
    fninit
    cld
    subq $32, %rsp
    call isr_handler
    addq $32, %rsp
    fxrstor (%rsp)
    movq %rbx, %rsp
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rbp
    popq %rdi
    popq %rsi
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax
    addq $16, %rsp
    iretq

.globl k_setjmp
k_setjmp:
    movq (%rsp), %rax
    movq %rax, 0(%rcx)
    leaq 8(%rsp), %rax
    movq %rax, 8(%rcx)
    movq %rbx, 16(%rcx)
    movq %rbp, 24(%rcx)
    movq %rsi, 32(%rcx)
    movq %rdi, 40(%rcx)
    movq %r12, 48(%rcx)
    movq %r13, 56(%rcx)
    movq %r14, 64(%rcx)
    movq %r15, 72(%rcx)
    movups %xmm6, 80(%rcx)
    movups %xmm7, 96(%rcx)
    movups %xmm8, 112(%rcx)
    movups %xmm9, 128(%rcx)
    movups %xmm10, 144(%rcx)
    movups %xmm11, 160(%rcx)
    movups %xmm12, 176(%rcx)
    movups %xmm13, 192(%rcx)
    movups %xmm14, 208(%rcx)
    movups %xmm15, 224(%rcx)
    xorl %eax, %eax
    ret

.globl k_longjmp
k_longjmp:
    movq 16(%rcx), %rbx
    movq 24(%rcx), %rbp
    movq 32(%rcx), %rsi
    movq 40(%rcx), %rdi
    movq 48(%rcx), %r12
    movq 56(%rcx), %r13
    movq 64(%rcx), %r14
    movq 72(%rcx), %r15
    movups 80(%rcx), %xmm6
    movups 96(%rcx), %xmm7
    movups 112(%rcx), %xmm8
    movups 128(%rcx), %xmm9
    movups 144(%rcx), %xmm10
    movups 160(%rcx), %xmm11
    movups 176(%rcx), %xmm12
    movups 192(%rcx), %xmm13
    movups 208(%rcx), %xmm14
    movups 224(%rcx), %xmm15
    movl %edx, %eax
    movq 8(%rcx), %rsp
    jmp *0(%rcx)

.data
.balign 8
.globl isr_table
isr_table:
.macro ISRQ n
    .quad isr\n
.endm
.set i, 0
.rept 48
    ISRQ %i
    .set i, i+1
.endr

.bss
.balign 16
    .space 262144
stack_top:
    .space 64
