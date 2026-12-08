#ifndef __UNWIND_REGISTERS__
#define __UNWIND_REGISTERS__

// The registers the C++ exception unwinder (lib/vitralStdC++/src/unwind.cpp) follows from frame to frame depend on the
// CPU mode the kernel is built for. Both classes offer the same interface, so the unwinder is the same in both builds.
#if defined(__x86_64__)
#include "kernel/x86_64/UnwindRegisters.h"
#elif defined(__i386__)
#include "kernel/i386/UnwindRegisters.h"
#else
#error "unsupported architecture"
#endif

#endif
