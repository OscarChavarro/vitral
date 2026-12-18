#include "programs/playSound/PlaySoundProgram.h"
#include "kernel/ArgList.h"

int
playSoundMain(int argc, char *argv[]);

int
PlaySoundProgram::main(const ArgList &args) {
    char *argv[ArgList::MAX_ARGS + 2];
    int argc = 0;
    argv[argc++] = const_cast<char *>("playsound");
    for (unsigned i = 0; i < args.count(); i++) {
        argv[argc++] = const_cast<char *>(args.at(i));
    }
    argv[argc] = nullptr;
    return playSoundMain(argc, argv);
}
