#include "programs/audioTest/AudioTestProgram.h"
#include "kernel/ArgList.h"

int
audioTestMain(int argc, char *argv[]);

int
AudioTestProgram::main(const ArgList &args) {
    char *argv[ArgList::MAX_ARGS + 2];
    int argc = 0;
    argv[argc++] = const_cast<char *>("audiotest");
    for (unsigned i = 0; i < args.count(); i++) {
        argv[argc++] = const_cast<char *>(args.at(i));
    }
    argv[argc] = nullptr;
    return audioTestMain(argc, argv);
}
