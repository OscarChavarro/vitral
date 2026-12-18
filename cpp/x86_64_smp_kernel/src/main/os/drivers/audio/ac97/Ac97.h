#ifndef __AC97__
#define __AC97__
#include "drivers/audio/SoundCard.h"
#include "drivers/pci/Pci.h"
#include "kernel/TrapFrame.h"

// The AC'97 controller of the Intel 82801 (ICH to ICH3), the one of QEMU's -device AC97: a codec (the mixer registers)
// behind a bus master with a ring of 32 descriptors for the PCM output. Its position is read from the ring whenever it
// is needed. The interrupt at the end of each fragment is only used with one CPU, where a process that sleeps, as the
// one that waits for room, would otherwise wake on a tick of the PIT, every 55 ms. Without variable rate audio in the
// codec, the rate is always 48000 Hz.
class Ac97 : public SoundCard {
public:
    static bool init();

    unsigned fragmentCount() const override { return DESCRIPTORS - 1; }
    size_t fragmentSize() const override { return FRAGMENT_SIZE; }
    unsigned setRate(unsigned hertz) override;
    void stop() override;
    uint8_t *nextFragment() override { return buffers + next * FRAGMENT_SIZE; }
    void submit(size_t bytes) override;
    unsigned pendingFragments() override;
    size_t pendingBytes() override;

private:
    static constexpr uint16_t MASTER_VOLUME = 0x02;
    static constexpr uint16_t HEADPHONE_VOLUME = 0x04;
    static constexpr uint16_t PCM_VOLUME = 0x18;
    static constexpr uint16_t EXTENDED_ID = 0x28;
    static constexpr uint16_t EXTENDED_CONTROL = 0x2A;
    static constexpr uint16_t FRONT_RATE = 0x2C;
    static constexpr uint16_t VENDOR_ID1 = 0x7C;
    static constexpr uint16_t VENDOR_ID2 = 0x7E;
    static constexpr uint16_t VARIABLE_RATE = 1;
    static constexpr uint16_t MASTER_0_DB = 0x0000;
    static constexpr uint16_t PCM_0_DB = 0x0808;

    static constexpr uint16_t OUT_RING = 0x10;
    static constexpr uint16_t OUT_CURRENT = 0x14;
    static constexpr uint16_t OUT_LAST = 0x15;
    static constexpr uint16_t OUT_STATUS = 0x16;
    static constexpr uint16_t OUT_REMAINING = 0x18;
    static constexpr uint16_t OUT_CONTROL = 0x1B;
    static constexpr uint16_t GLOBAL_CONTROL = 0x2C;
    static constexpr uint16_t GLOBAL_STATUS = 0x30;
    static constexpr uint16_t CODEC_SEMAPHORE = 0x34;
    static constexpr uint16_t STATUS_HALTED = 1;
    static constexpr uint16_t STATUS_EVENTS = 0x1C;
    static constexpr uint8_t CONTROL_RUN = 1;
    static constexpr uint8_t CONTROL_RESET = 2;
    static constexpr uint8_t CONTROL_INTERRUPT = 0x10;
    static constexpr uint16_t DESCRIPTOR_INTERRUPT = 1u << 15;
    static constexpr uint32_t GLOBAL_NO_COLD_RESET = 2;
    static constexpr uint32_t GLOBAL_CODEC_READY = 1u << 8;

    static constexpr unsigned FIXED_RATE = 48000;
    static constexpr unsigned MIN_RATE = 8000;
    static constexpr unsigned DESCRIPTORS = 32;
    static constexpr size_t FRAGMENT_SIZE = 4096;
    static constexpr unsigned CODEC_TIMEOUT_MS = 1000;
    static constexpr unsigned SPINS = 100000;

    // The length is in samples of 16 bits, not in frames.
    class Descriptor {
    public:
        uint32_t address;
        uint16_t samples;
        uint16_t flags;
    };
    static_assert(sizeof(Descriptor) == 8, "descriptors are 8 bytes");

    Ac97(uint16_t mixerPort, uint16_t busMasterPort);

    bool start();
    bool waitCodec();
    uint16_t readCodec(uint16_t reg);
    void writeCodec(uint16_t reg, uint16_t value);
    void useInterrupt(uint8_t line);
    static TrapFrame *onIrq(TrapFrame *frame);
    static bool ioBar(const Pci::Location &at, unsigned index, uint16_t &port);

    uint16_t mixer;
    uint16_t busMaster;
    bool variableRate;
    bool running;
    bool interrupts;
    volatile Descriptor *ring;
    uint8_t *buffers;
    unsigned next;

    static Ac97 *instance;
};

#endif
