#include "tests/exceptionTest/ExceptionTestProgram.h"
#include "kernel/Program.h"

int
exceptionTestMain(int argc, char *argv[]);

int
ExceptionTestProgram::main(const ArgList &args) {
    char *argv[ArgList::MAX_ARGS + 2];
    int argc = 0;
    argv[argc++] = const_cast<char *>("exceptiontest");
    for (unsigned i = 0; i < args.count(); i++) {
        argv[argc++] = const_cast<char *>(args.at(i));
    }
    argv[argc] = nullptr;
    return exceptionTestMain(argc, argv);
}

static const Program exceptionTestProgram __attribute__((section(".programs"), used)) = {
    "exceptiontest", &ExceptionTestProgram::main, false};
