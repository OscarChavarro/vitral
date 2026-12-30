#ifndef __TERMINAL__
#define __TERMINAL__

#include <termios.h>

#include "java/io/OutputStream.h"
#include "java/lang/Runnable.h"
#include "java/util/ArrayList.h"

/**
The terminal of the program: the keys arrive without waiting for a return and
without echo, and what is written waits for `flush`. The previous state comes
back in `close`, that has to be called also after a signal.

As a task (`run`), it wakes up a `waitForInput` of other thread.
*/
class Terminal : public java::OutputStream, public java::Runnable {
  private:
    static const int BITS_PER_CHARACTER = 10;

    struct termios previousState;
    bool opened;
    int wakeUpPipe[2];
    long bitsPerSecond;
    java::ArrayList<unsigned char> pending;

    static void onSignal(int signalNumber);
    void writeAll(const unsigned char *bytesRef, long count);

    Terminal(const Terminal &);
    Terminal &operator=(const Terminal &);

  public:
    Terminal();
    ~Terminal() override;

    /** @return false if the standard input or output is not a terminal */
    bool open();
    void close() override;
    /** @return true after a signal that asks the program to end */
    static bool isInterrupted();
    /** @param value 0 for no limit */
    void setBitsPerSecond(long value) { bitsPerSecond = value; }

    void write(int value) override;
    void write(const unsigned char *bufferRef, int offset, int length) override;
    void flush() override;

    /**
    @param outBytes what arrived, perhaps nothing
    @return false when the terminal was closed
    */
    bool waitForInput(int milliseconds, java::ArrayList<int> &outBytes);
    void run() override;
};

#endif
