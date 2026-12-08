/* Register capture and resume of the C++ exception unwinder (kernel/i386/UnwindRegisters.h: values[] holds the
   DWARF registers eax ecx edx ebx esp ebp esi edi and the return address, 4 bytes each). */
    .code32
    .text

/* void captureUnwindRegisters(UnwindRegisters *registers): the argument is on the stack. Stores ebx, ebp, esi and
   edi, the stack pointer after the return and the return address. */
    .globl vitralUnwindCapture
    .type vitralUnwindCapture, @function
vitralUnwindCapture:
    movl 4(%esp), %eax
    movl %ebx, 12(%eax)
    movl %ebp, 20(%eax)
    movl %esi, 24(%eax)
    movl %edi, 28(%eax)
    leal 4(%esp), %ecx
    movl %ecx, 16(%eax)
    movl (%esp), %ecx
    movl %ecx, 32(%eax)
    ret
    .size vitralUnwindCapture, . - vitralUnwindCapture

/* void resumeUnwindRegisters(const UnwindRegisters *registers): writes the program counter just below the new stack
   pointer (in the frames being left), loads ebx, ebp, esi, edi, edx and eax, switches to the new stack and returns
   to the program counter. */
    .globl vitralUnwindResume
    .type vitralUnwindResume, @function
vitralUnwindResume:
    movl 4(%esp), %eax
    movl 16(%eax), %ecx
    subl $4, %ecx
    movl 32(%eax), %edx
    movl %edx, (%ecx)
    movl 12(%eax), %ebx
    movl 20(%eax), %ebp
    movl 24(%eax), %esi
    movl 28(%eax), %edi
    movl 8(%eax), %edx
    movl 0(%eax), %eax
    movl %ecx, %esp
    ret
    .size vitralUnwindResume, . - vitralUnwindResume
