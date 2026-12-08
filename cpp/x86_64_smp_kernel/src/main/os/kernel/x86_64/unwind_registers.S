/* Register capture and resume of the C++ exception unwinder (kernel/x86_64/UnwindRegisters.h: values[] holds the
   DWARF registers rax rdx rcx rbx rsi rdi rbp rsp r8..r15 and the return address, 8 bytes each). */
    .code64
    .text

/* void captureUnwindRegisters(UnwindRegisters *registers): rdi = registers. Stores rbx, rbp and r12-r15, the stack
   pointer after the return and the return address. */
    .globl vitralUnwindCapture
    .type vitralUnwindCapture, @function
vitralUnwindCapture:
    movq %rbx, 24(%rdi)
    movq %rbp, 48(%rdi)
    movq %r12, 96(%rdi)
    movq %r13, 104(%rdi)
    movq %r14, 112(%rdi)
    movq %r15, 120(%rdi)
    leaq 8(%rsp), %rax
    movq %rax, 56(%rdi)
    movq (%rsp), %rax
    movq %rax, 128(%rdi)
    ret
    .size vitralUnwindCapture, . - vitralUnwindCapture

/* void resumeUnwindRegisters(const UnwindRegisters *registers): rdi = registers. Writes the program counter just
   below the new stack pointer (in the frames being left), loads rbx, rbp, r12-r15, rdx and rax, switches to the new
   stack and returns to the program counter. */
    .globl vitralUnwindResume
    .type vitralUnwindResume, @function
vitralUnwindResume:
    movq 56(%rdi), %rcx
    subq $8, %rcx
    movq 128(%rdi), %rax
    movq %rax, (%rcx)
    movq 24(%rdi), %rbx
    movq 48(%rdi), %rbp
    movq 96(%rdi), %r12
    movq 104(%rdi), %r13
    movq 112(%rdi), %r14
    movq 120(%rdi), %r15
    movq 8(%rdi), %rdx
    movq 0(%rdi), %rax
    movq %rcx, %rsp
    ret
    .size vitralUnwindResume, . - vitralUnwindResume
