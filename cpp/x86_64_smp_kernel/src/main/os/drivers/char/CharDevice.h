#ifndef __CHAR_DEVICE__
#define __CHAR_DEVICE__
#include <stdint.h>
#include "fs/Err.h"
#include <stddef.h>

class Tty;

class CharDevice {
public:
    static constexpr unsigned NAME_LENGTH = 16;

    virtual ~CharDevice() {}
    CharDevice(const CharDevice &) = delete;
    CharDevice &operator=(const CharDevice &) = delete;

    const char *directory() const { return directoryBuffer[0] ? directoryBuffer : nullptr; }
    const char *name() const { return nameBuffer; }
    // Each open() of the file that succeeds is followed by a close(), also when its process ends without calling it.
    virtual int64_t open() { return 0; }
    virtual void close() {}
    virtual int64_t read(void *buffer, size_t count) = 0;
    virtual int64_t write(const void *, size_t) { return -Err::INVAL; }
    virtual bool readable() = 0;
    virtual bool writable() { return true; }
    virtual int64_t ioctl(uint64_t, void *) { return -Err::NOTTY; }
    // The terminal this device is, for what needs one (a process's standard input and output), or null.
    virtual Tty *asTty() { return nullptr; }

protected:
    CharDevice(const char *deviceDirectory, const char *deviceName);

private:
    char directoryBuffer[NAME_LENGTH];
    char nameBuffer[NAME_LENGTH];
};

#endif
