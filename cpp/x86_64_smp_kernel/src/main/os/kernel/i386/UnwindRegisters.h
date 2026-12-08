#ifndef __KERNEL_I386_UNWIND_REGISTERS__
#define __KERNEL_I386_UNWIND_REGISTERS__
#include <stdint.h>

// A frame's registers for the C++ exception unwinder, by their DWARF numbers: eax, ecx, edx, ebx, esp, ebp, esi, edi,
// then the return address. kernel/i386/unwind_registers.S uses the offsets of values.
class UnwindRegisters {
public:
    static constexpr int COUNT = 9;
    static constexpr int STACK_POINTER = 4;
    static constexpr int PROGRAM_COUNTER = 8;
    // Where a landing pad finds the exception and the switch value of its handler (__builtin_eh_return_data_regno)
    static constexpr int EXCEPTION_OBJECT = 0;
    static constexpr int HANDLER_SWITCH = 2;

    UnwindRegisters() : values() {}
    uintptr_t get(int index) const { return values[index]; }
    void set(int index, uintptr_t value) { values[index] = value; }

private:
    uintptr_t values[COUNT];
};

// kernel/i386/unwind_registers.S. The capture stores the callee saved registers, and the stack pointer and program
// counter its caller has once the call returns. The resume loads the callee saved registers, the stack pointer and
// the two registers of a landing pad, and jumps to the program counter.
void
captureUnwindRegisters(UnwindRegisters *registers) asm("vitralUnwindCapture");
[[noreturn]] void
resumeUnwindRegisters(const UnwindRegisters *registers) asm("vitralUnwindResume");

#endif
