#include "drivers/audio/DspDevice.h"
#include "drivers/audio/AudioIoctl.h"
#include "drivers/char/CharDevices.h"
#include "lib/vitralKernel/LockGuard.h"
#include "lib/vitralKernel/Memory.h"

DspDevice::DspDevice(SoundCard *soundCard)
    : CharDevice(nullptr, "dsp"), card(soundCard), busy(false), fragmentBits(DEFAULT_FRAGMENT_BITS),
      fragments(MIN_FRAGMENTS), filled(0) {}

bool
DspDevice::add(SoundCard *card) {
    DspDevice *device = new DspDevice(card);
    if (!CharDevices::add(device)) {
        delete device;
        return false;
    }
    return true;
}

int64_t
DspDevice::open() {
    LockGuard guard(lock);
    if (busy) {
        return -Err::BUSY;
    }
    busy = true;
    reset();
    setFragment(DEFAULT_FRAGMENT_BITS, card->fragmentCount());
    card->setRate(DEFAULT_RATE);
    return 0;
}

void
DspDevice::close() {
    LockGuard guard(lock);
    submitFilled();
    busy = false;
}

void
DspDevice::reset() {
    card->stop();
    filled = 0;
}

void
DspDevice::setFragment(unsigned bits, unsigned count) {
    fragmentBits = bits < MIN_FRAGMENT_BITS ? MIN_FRAGMENT_BITS : bits;
    while (fragmentBits >= 8 * sizeof(size_t) || ((size_t)1 << fragmentBits) > card->fragmentSize()) {
        fragmentBits--;
    }
    fragments = count < MIN_FRAGMENTS ? MIN_FRAGMENTS : count;
    if (fragments > card->fragmentCount()) {
        fragments = card->fragmentCount();
    }
}

unsigned
DspDevice::freeFragments() {
    unsigned pending = card->pendingFragments();
    return pending < fragments ? fragments - pending : 0;
}

// The fragment being filled, also when it is not complete; a frame cut in its middle is lost.
void
DspDevice::submitFilled() {
    size_t bytes = filled - filled % SoundCard::FRAME_BYTES;
    if (bytes) {
        card->submit(bytes);
    }
    filled = 0;
}

int64_t
DspDevice::write(const void *buffer, size_t count) {
    LockGuard guard(lock);
    const uint8_t *in = (const uint8_t *)buffer;
    const size_t fragmentBytes = (size_t)1 << fragmentBits;
    size_t done = 0;
    while (done < count && freeFragments()) {
        size_t chunk = fragmentBytes - filled;
        if (chunk > count - done) {
            chunk = count - done;
        }
        Memory::copy(card->nextFragment() + filled, in + done, chunk);
        filled += chunk;
        done += chunk;
        if (filled == fragmentBytes) {
            submitFilled();
        }
    }
    return done || !count ? (int64_t)done : -Err::AGAIN;
}

bool
DspDevice::writable() {
    LockGuard guard(lock);
    return freeFragments() != 0;
}

int64_t
DspDevice::ioctl(uint64_t request, void *argument) {
    LockGuard guard(lock);
    if (request == AudioIoctl::RESET) {
        reset();
        return 0;
    }
    if (!argument) {
        return -Err::FAULT;
    }
    int32_t &value = *(int32_t *)argument;
    switch (request) {
    case AudioIoctl::SET_RATE:
        value = (int32_t)card->setRate(value > 0 ? (unsigned)value : DEFAULT_RATE);
        return 0;
    case AudioIoctl::SET_FORMAT:
    case AudioIoctl::GET_FORMATS:
        value = AudioIoctl::FORMAT_S16_LE;
        return 0;
    case AudioIoctl::SET_CHANNELS:
        value = (int32_t)SoundCard::CHANNELS;
        return 0;
    case AudioIoctl::SET_FRAGMENT:
        if (filled || card->pendingFragments()) {
            return -Err::INVAL;
        }
        setFragment((uint32_t)value & 0xFFFF, (uint32_t)value >> 16);
        value = (int32_t)(fragments << 16 | fragmentBits);
        return 0;
    case AudioIoctl::GET_SPACE: {
        AudioIoctl::Space &space = *(AudioIoctl::Space *)argument;
        unsigned available = freeFragments();
        space.fragmentsTotal = (int32_t)fragments;
        space.fragmentBytes = (int32_t)1 << fragmentBits;
        space.fragments = (int32_t)(available && filled ? available - 1 : available);
        space.bytes = available ? (int32_t)available * space.fragmentBytes - (int32_t)filled : 0;
        return 0;
    }
    case AudioIoctl::GET_DELAY:
        value = (int32_t)(card->pendingBytes() + filled);
        return 0;
    default:
        return -Err::INVAL;
    }
}
