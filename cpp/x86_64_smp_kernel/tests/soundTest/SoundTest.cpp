// The self-test of /dev/dsp (soundtest): one opening at a time, the requests of OSS, the limit of the fragments, poll()
// and the pace of the card. It needs a sound card, plays silence and returns 1 when something fails.
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/soundcard.h>
#include <time.h>
#include <unistd.h>

static const char *const SOUND_DEVICE = "/dev/dsp";
static const int SOUND_RATE = 48000;
static const int SOUND_FRAME_BYTES = 4;
static const int SOUND_FRAGMENT_BITS = 11;
static const int SOUND_FRAGMENTS = 8;

class SoundTestResults {
public:
    SoundTestResults() : passed(0), failed(0) {}

    void check(bool ok, const char *what) {
        printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
        (ok ? passed : failed)++;
    }
    int getPassed() const { return passed; }
    int getFailed() const { return failed; }

private:
    int passed;
    int failed;
};

static long long
milliseconds() {
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * 1000LL + now.tv_nsec / 1000000;
}

static int
request(int dsp, unsigned long what, int value) { return ioctl(dsp, what, &value) < 0 ? -errno : value; }

static int
delayOf(int dsp) { return request(dsp, SNDCTL_DSP_GETODELAY, 0); }

static int
fill(int dsp, const char *silence, int size) {
    int written = 0;
    for (;;) {
        const int count = (int)write(dsp, silence, (size_t)size);
        if (count < 0) {
            return errno == EAGAIN ? written : -errno;
        }
        written += count;
    }
}

static int
openSound() { return open(SOUND_DEVICE, O_WRONLY | O_NONBLOCK); }

int
main(int, char *[]) {
    static char silence[16384];
    memset(silence, 0, sizeof(silence));
    SoundTestResults results;
    int dsp = openSound();
    if (dsp < 0) {
        printf("soundtest: cannot open %s: %s\n", SOUND_DEVICE, strerror(errno));
        return 1;
    }
    results.check(openSound() < 0 && errno == EBUSY, "only one opening at a time");
    results.check(read(dsp, silence, 4) < 0, "not readable");
    results.check(request(dsp, SNDCTL_DSP_SETFMT, 8) == AFMT_S16_LE, "the format is 16 bits");
    results.check(request(dsp, SNDCTL_DSP_CHANNELS, 1) == 2, "stereo");
    const int rate = request(dsp, SNDCTL_DSP_SPEED, SOUND_RATE);
    results.check(rate == SOUND_RATE, "48000 Hz");
    results.check(request(dsp, SNDCTL_DSP_SPEED, 1000000) == SOUND_RATE, "a rate that is too high goes to the nearest");
    const int low = request(dsp, SNDCTL_DSP_SPEED, 1);
    results.check(low >= 8000 && low <= SOUND_RATE, "and one that is too low");
    request(dsp, SNDCTL_DSP_SPEED, SOUND_RATE);
    results.check(request(dsp, 0x1234, 0) == -EINVAL, "an unknown request fails");
    results.check((request(dsp, SNDCTL_DSP_SETFRAGMENT, 2 << 16 | 1) & 0xFFFF) == 8, "fragments of 256 bytes or more");
    results.check((request(dsp, SNDCTL_DSP_SETFRAGMENT, 0x7FFF0000 | 30) & 0xFFFF) == 12, "and of 4096 or less");
    request(dsp, SNDCTL_DSP_SETFRAGMENT, SOUND_FRAGMENTS << 16 | SOUND_FRAGMENT_BITS);

    audio_buf_info space;
    ioctl(dsp, SNDCTL_DSP_GETOSPACE, &space);
    const int size = space.fragstotal * space.fragsize;
    results.check(space.fragsize == 1 << SOUND_FRAGMENT_BITS && space.fragstotal >= SOUND_FRAGMENTS &&
                      space.fragments == space.fragstotal && space.bytes == size, "an empty buffer");
    results.check(delayOf(dsp) == 0, "without delay");

    write(dsp, silence, 100);
    ioctl(dsp, SNDCTL_DSP_GETOSPACE, &space);
    results.check(delayOf(dsp) == 100 && space.bytes == size - 100 && space.fragments == space.fragstotal - 1,
                  "a fragment that is not complete waits");
    results.check(request(dsp, SNDCTL_DSP_SETFRAGMENT, 2 << 16 | 10) == -EINVAL, "the fragments do not change then");
    ioctl(dsp, SNDCTL_DSP_RESET, nullptr);
    results.check(delayOf(dsp) == 0, "a reset forgets it");

    const int written = fill(dsp, silence, sizeof(silence));
    results.check(written >= size && written < 2 * size + 32768, "a write takes what fits");
    pollfd room = {dsp, POLLOUT, 0};
    const int full = poll(&room, 1, 0);
    results.check(full == 0 || delayOf(dsp) < size, "poll() says that there is no room");
    const long long before = milliseconds();
    results.check(poll(&room, 1, 1000) == 1 && milliseconds() - before < 500, "and wakes when there is");

    const long long start = milliseconds();
    long long given = 0;
    const int first = delayOf(dsp);
    while (milliseconds() - start < 1000) {
        const int count = fill(dsp, silence, sizeof(silence));
        given += count > 0 ? count : 0;
        poll(&room, 1, 20);
    }
    const long long elapsed = milliseconds() - start;
    const long long heard = (first + given - delayOf(dsp)) / SOUND_FRAME_BYTES * 1000 / SOUND_RATE;
    printf("  %d ms heard in %d ms\n", (int)heard, (int)elapsed);
    results.check(heard > elapsed * 8 / 10 && heard < elapsed * 12 / 10, "the card plays at the pace of the clock");

    close(dsp);
    dsp = openSound();
    results.check(dsp >= 0 && delayOf(dsp) == 0, "opened again, it starts empty");
    write(dsp, silence, 1 << SOUND_FRAGMENT_BITS);
    const long long end = milliseconds() + 1000;
    while (delayOf(dsp) > 0 && milliseconds() < end) {
        usleep(1000);
    }
    results.check(delayOf(dsp) == 0, "it stops at the end of the last fragment");
    write(dsp, silence, 1 << SOUND_FRAGMENT_BITS);
    results.check(delayOf(dsp) > 0, "and goes on with the next one");
    close(dsp);
    printf("soundtest: %d passed, %d failed\n", results.getPassed(), results.getFailed());
    return results.getFailed() == 0 ? 0 : 1;
}
