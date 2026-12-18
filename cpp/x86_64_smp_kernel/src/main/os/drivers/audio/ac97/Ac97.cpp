#include "drivers/audio/ac97/Ac97.h"
#include "drivers/audio/DspDevice.h"
#include "kernel/Clock.h"
#include "kernel/Interrupts.h"
#include "kernel/KernelLog.h"
#include "kernel/PhysicalMemory.h"
#include "kernel/Pic.h"
#include "kernel/Scheduler.h"
#include "kernel/Smp.h"
#include "lib/vitralKernel/Ports.h"

Ac97 *Ac97::instance = nullptr;

Ac97::Ac97(uint16_t mixerPort, uint16_t busMasterPort)
    : mixer(mixerPort), busMaster(busMasterPort), variableRate(false), running(false), interrupts(false), ring(nullptr),
      buffers(nullptr), next(0) {}

bool
Ac97::init() {
    static const uint16_t DEVICES[] = {0x2415, 0x2425, 0x2445, 0x2485};
    Pci::Location at;
    bool found = false;
    for (uint16_t device : DEVICES) {
        if (Pci::find(0x8086, device, at)) {
            found = true;
            break;
        }
    }
    if (!found) {
        return false;
    }
    uint16_t mixerPort;
    uint16_t busMasterPort;
    if (!ioBar(at, 0, mixerPort) || !ioBar(at, 1, busMasterPort)) {
        kprintf("Sound: AC'97 found but its I/O ports are unusable\n");
        return false;
    }
    uint16_t command = Pci::read16(at, Pci::COMMAND);
    command |= Pci::COMMAND_IO | Pci::COMMAND_BUS_MASTER;
    command &= ~Pci::COMMAND_INTERRUPT_DISABLE;
    Pci::write16(at, Pci::COMMAND, command);

    Ac97 *card = new Ac97(mixerPort, busMasterPort);
    if (!card->start()) {
        kprintf("Sound: AC'97 initialisation failed\n");
        delete card;
        return false;
    }
    if (!DspDevice::add(card)) {
        kprintf("Sound: cannot register /dev/dsp\n");
        return false;
    }
    if (!Smp::isSmp()) {
        card->useInterrupt((uint8_t)Pci::read32(at, Pci::INTERRUPT_LINE));
    }
    kprintf("Sound: /dev/dsp Intel AC'97 (PCI %u:%u.%u), codec %04x%04x, %s\n", (uint32_t)at.bus, (uint32_t)at.device,
            (uint32_t)at.function, (uint32_t)card->readCodec(VENDOR_ID1), (uint32_t)card->readCodec(VENDOR_ID2),
            card->variableRate ? "variable rate" : "48000 Hz only");
    return true;
}

bool
Ac97::ioBar(const Pci::Location &at, unsigned index, uint16_t &port) {
    uint32_t bar = Pci::read32(at, (uint8_t)(Pci::BAR0 + index * 4));
    port = (uint16_t)(bar & ~3u);
    return (bar & 1) && port;
}

bool
Ac97::start() {
    const uint64_t frames = (DESCRIPTORS * FRAGMENT_SIZE) / PhysicalMemory::FRAME;
    Ports::outl((uint16_t)(busMaster + GLOBAL_CONTROL), GLOBAL_NO_COLD_RESET);
    uint64_t start = Clock::uptimeMs();
    while (!(Ports::inl((uint16_t)(busMaster + GLOBAL_STATUS)) & GLOBAL_CODEC_READY)) {
        if (Clock::uptimeMs() - start > CODEC_TIMEOUT_MS) {
            return false;
        }
        asm volatile("pause");
    }
    uint64_t memory = PhysicalMemory::allocContiguous(frames + 1, 1ull << 32);
    if (!memory) {
        return false;
    }
    buffers = (uint8_t *)(uintptr_t)memory;
    ring = (volatile Descriptor *)(buffers + DESCRIPTORS * FRAGMENT_SIZE);
    for (unsigned i = 0; i < DESCRIPTORS; i++) {
        ring[i].address = (uint32_t)(uintptr_t)(buffers + i * FRAGMENT_SIZE);
        ring[i].samples = 0;
        ring[i].flags = 0;
    }
    writeCodec(MASTER_VOLUME, MASTER_0_DB);
    writeCodec(HEADPHONE_VOLUME, MASTER_0_DB);
    writeCodec(PCM_VOLUME, PCM_0_DB);
    variableRate = readCodec(EXTENDED_ID) & VARIABLE_RATE;
    if (variableRate) {
        writeCodec(EXTENDED_CONTROL, readCodec(EXTENDED_CONTROL) | VARIABLE_RATE);
    }
    stop();
    return true;
}

void
Ac97::useInterrupt(uint8_t line) {
    instance = this;
    if (!Interrupts::addSharedIrqHandler(line, onIrq)) {
        kprintf("Sound: AC'97 without an interrupt line (%u), the sound may have gaps\n", (uint32_t)line);
        return;
    }
    interrupts = true;
    Pic::unmask(line);
}

TrapFrame *
Ac97::onIrq(TrapFrame *frame) {
    const uint16_t status = (uint16_t)(instance->busMaster + OUT_STATUS);
    if (!(Ports::inw(status) & STATUS_EVENTS)) {
        return frame;
    }
    Ports::outw(status, STATUS_EVENTS);
    return Scheduler::isRunning() ? Scheduler::wakePolling(frame) : frame;
}

// Reading the semaphore takes it; the access to the codec that follows gives it back.
bool
Ac97::waitCodec() {
    for (unsigned spin = 0; spin < SPINS; spin++) {
        if (!(Ports::inb((uint16_t)(busMaster + CODEC_SEMAPHORE)) & 1)) {
            return true;
        }
        asm volatile("pause");
    }
    return false;
}

uint16_t
Ac97::readCodec(uint16_t reg) {
    waitCodec();
    return Ports::inw((uint16_t)(mixer + reg));
}

void
Ac97::writeCodec(uint16_t reg, uint16_t value) {
    waitCodec();
    Ports::outw((uint16_t)(mixer + reg), value);
}

unsigned
Ac97::setRate(unsigned hertz) {
    if (!variableRate) {
        return FIXED_RATE;
    }
    hertz = hertz < MIN_RATE ? MIN_RATE : hertz > FIXED_RATE ? FIXED_RATE : hertz;
    writeCodec(FRONT_RATE, (uint16_t)hertz);
    return readCodec(FRONT_RATE);
}

void
Ac97::stop() {
    const uint16_t control = (uint16_t)(busMaster + OUT_CONTROL);
    Ports::outb(control, 0);
    for (unsigned spin = 0; spin < SPINS && !(Ports::inw((uint16_t)(busMaster + OUT_STATUS)) & STATUS_HALTED); spin++) {
        asm volatile("pause");
    }
    Ports::outb(control, CONTROL_RESET);
    for (unsigned spin = 0; spin < SPINS && (Ports::inb(control) & CONTROL_RESET); spin++) {
        asm volatile("pause");
    }
    Ports::outl((uint16_t)(busMaster + OUT_RING), (uint32_t)(uintptr_t)ring);
    running = false;
    next = 0;
}

void
Ac97::submit(size_t bytes) {
    ring[next].samples = (uint16_t)(bytes / 2);
    ring[next].flags = interrupts ? DESCRIPTOR_INTERRUPT : 0;
    asm volatile("" : : : "memory");
    Ports::outb((uint16_t)(busMaster + OUT_LAST), (uint8_t)next);
    next = (next + 1) % DESCRIPTORS;
    if (!running) {
        Ports::outw((uint16_t)(busMaster + OUT_STATUS), STATUS_EVENTS);
        Ports::outb((uint16_t)(busMaster + OUT_CONTROL), interrupts ? CONTROL_RUN | CONTROL_INTERRUPT : CONTROL_RUN);
        running = true;
    }
}

// The card may go on between both reads: then it has one fragment less than what is told, never more.
unsigned
Ac97::pendingFragments() {
    if (!running || (Ports::inw((uint16_t)(busMaster + OUT_STATUS)) & STATUS_HALTED)) {
        return 0;
    }
    unsigned current = Ports::inb((uint16_t)(busMaster + OUT_CURRENT)) % DESCRIPTORS;
    return (next + DESCRIPTORS - 1 - current) % DESCRIPTORS + 1;
}

size_t
Ac97::pendingBytes() {
    unsigned pending = pendingFragments();
    if (!pending) {
        return 0;
    }
    size_t samples = Ports::inw((uint16_t)(busMaster + OUT_REMAINING));
    for (unsigned i = 1; i < pending; i++) {
        samples += ring[(next + DESCRIPTORS - i) % DESCRIPTORS].samples;
    }
    return samples * 2;
}
