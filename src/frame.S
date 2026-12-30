/* SPDX-License-Identifier: MIT */
/* Private calling conventions of Clang's Windows prologues.
   The page containing the current stack pointer is already present.
   Read the last byte of each intervening lower page, in order. */
#if defined(__MINGW32__)
# if defined(__i386__)
#  define FRAME __alloca
# else
#  define FRAME ___chkstk_ms
# endif
#else
# define FRAME __chkstk
#endif

#if defined(__i386__)
/* No SEH handlers are defined or registered by this translation unit. */
@feat.00 = 1
#endif

.text
.globl FRAME
.def FRAME
.scl 2
.type 32
.endef
#if defined(__x86_64__)
.seh_proc FRAME
FRAME:
    /* Clang can keep variables live in R10 and R11 across this call.
       RAX still carries the byte count for the caller's subtraction. */
    subq $16, %rsp
    .seh_stackalloc 16
    .seh_endprologue
    movq %r10, 0(%rsp)
    movq %r11, 8(%rsp)
    leaq 24(%rsp), %r11
    subq %rax, %r11
    jnc .Lwalk
    xorl %r11d, %r11d
.Lwalk:
    movq %rsp, %r10
    andq $-4096, %r10
.Lpage:
    cmpq %r10, %r11
    jae .Ldone
    testb $0, -1(%r10)
    subq $4096, %r10
    jmp .Lpage
.Ldone:
    movq 8(%rsp), %r11
    movq 0(%rsp), %r10
    addq $16, %rsp
    retq
.seh_endproc
#elif defined(__i386__)
FRAME:
    /* EAX carries the byte count. Preserve all other general registers.
       The x86 caller expects the allocation to be live on return. */
    testl %eax, %eax
    jz .Ldone
    cmpl $4, %eax
    jne .Lprepare
    pushl (%esp)
    retl
.Lprepare:
    pushl %ecx
    leal 8(%esp), %ecx
    subl %eax, %ecx
    jnc .Lwalk
    xorl %ecx, %ecx
.Lwalk:
    movl %esp, %eax
    andl $-4096, %eax
.Lpage:
    cmpl %eax, %ecx
    jae .Lmove
    testb $0, -1(%eax)
    subl $4096, %eax
    jmp .Lpage
.Lmove:
    movl %esp, %eax
    movl %ecx, %esp
    movl (%eax), %ecx
    pushl 4(%eax)
.Ldone:
    retl
#else
#error unsupported stack convention
#endif
