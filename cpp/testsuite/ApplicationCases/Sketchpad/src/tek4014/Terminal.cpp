#include <cerrno>
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

#include "tek4014/Terminal.h"

static volatile sig_atomic_t interrupted = 0;
static const int SIGNALS[] = {SIGINT, SIGTERM, SIGHUP, SIGQUIT};

Terminal::Terminal() : opened(false), bitsPerSecond(0)
{
    memset(&previousState, 0, sizeof(previousState));
    wakeUpPipe[0] = -1;
    wakeUpPipe[1] = -1;
}

Terminal::~Terminal()
{
    close();
}

void
Terminal::onSignal(int /*signalNumber*/)
{
    interrupted = 1;
}

bool
Terminal::isInterrupted()
{
    return interrupted != 0;
}

bool
Terminal::open()
{
    if ( !isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO) || tcgetattr(STDIN_FILENO, &previousState) != 0 ||
        pipe(wakeUpPipe) != 0 ) {
        return false;
    }
    for ( int i = 0; i < 2; i++ ) {
        fcntl(wakeUpPipe[i], F_SETFL, O_NONBLOCK);
    }
    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_handler = &Terminal::onSignal;
    for ( int i = 0; i < static_cast<int>(sizeof(SIGNALS) / sizeof(int)); i++ ) {
        sigaction(SIGNALS[i], &action, nullptr);
    }
    struct termios raw = previousState;
    raw.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO | IEXTEN);
    raw.c_iflag &= ~static_cast<tcflag_t>(ICRNL | INLCR | IGNCR | IXON | ISTRIP);
    raw.c_oflag &= ~static_cast<tcflag_t>(OPOST);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    opened = tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0;
    return opened;
}

void
Terminal::close()
{
    if ( opened ) {
        bitsPerSecond = 0;
        flush();
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &previousState);
        opened = false;
    }
    for ( int i = 0; i < 2; i++ ) {
        if ( wakeUpPipe[i] >= 0 ) {
            ::close(wakeUpPipe[i]);
            wakeUpPipe[i] = -1;
        }
    }
}

void
Terminal::write(int value)
{
    pending.add(static_cast<unsigned char>(value));
}

void
Terminal::write(const unsigned char *bufferRef, int offset, int length)
{
    for ( int i = 0; i < length; i++ ) {
        pending.add(bufferRef[offset + i]);
    }
}

void
Terminal::writeAll(const unsigned char *bytesRef, long count)
{
    while ( count > 0 ) {
        const ssize_t written = ::write(STDOUT_FILENO, bytesRef, static_cast<size_t>(count));
        if ( written < 0 && errno != EINTR ) {
            return;
        }
        if ( written > 0 ) {
            bytesRef += written;
            count -= written;
        }
    }
}

void
Terminal::flush()
{
    const long size = pending.size();
    if ( size == 0 ) {
        return;
    }
    const unsigned char *bytesRef = ArrayListStorage::data(pending);
    // At a limited speed, by pieces of a twentieth of a second
    const long piece = bitsPerSecond == 0 ? size :
        java::Math::max(1L, bitsPerSecond / (20L * BITS_PER_CHARACTER));
    for ( long start = 0; start < size; start += piece ) {
        const long count = java::Math::min(piece, size - start);
        writeAll(bytesRef + start, count);
        if ( bitsPerSecond != 0 && !isInterrupted() ) {
            usleep(static_cast<useconds_t>(1000000L * BITS_PER_CHARACTER * count / bitsPerSecond));
        }
    }
    pending.clear();
}

bool
Terminal::waitForInput(int milliseconds, java::ArrayList<int> &outBytes)
{
    struct pollfd watched[2];
    memset(watched, 0, sizeof(watched));
    watched[0].fd = STDIN_FILENO;
    watched[0].events = POLLIN;
    watched[1].fd = wakeUpPipe[0];
    watched[1].events = POLLIN;
    outBytes.clear();
    if ( poll(watched, 2, milliseconds) <= 0 ) {
        return true;
    }
    unsigned char bytes[256];
    if ( (watched[1].revents & POLLIN) != 0 ) {
        while ( read(wakeUpPipe[0], bytes, sizeof(bytes)) > 0 ) {
        }
    }
    if ( watched[0].revents != 0 ) {
        const ssize_t count = read(STDIN_FILENO, bytes, sizeof(bytes));
        for ( ssize_t i = 0; i < count; i++ ) {
            outBytes.add(bytes[i]);
        }
        return count > 0 || (count < 0 && errno == EINTR);
    }
    return true;
}

void
Terminal::run()
{
    const unsigned char byte = 0;
    // If the pipe is full it already wakes up
    if ( ::write(wakeUpPipe[1], &byte, 1) < 0 ) {
        return;
    }
}
