#include "tests/soundTest/SoundTestProgram.h"
#include "kernel/Program.h"

int
soundTestMain(int argc, char *argv[]);

int
SoundTestProgram::main(const ArgList &args) {
    char *argv[ArgList::MAX_ARGS + 2];
    int argc = 0;
    argv[argc++] = const_cast<char *>("soundtest");
    for (unsigned i = 0; i < args.count(); i++) {
        argv[argc++] = const_cast<char *>(args.at(i));
    }
    argv[argc] = nullptr;
    return soundTestMain(argc, argv);
}

static const Program soundTestProgram __attribute__((section(".programs"), used)) = {
    "soundtest", &SoundTestProgram::main, false};
