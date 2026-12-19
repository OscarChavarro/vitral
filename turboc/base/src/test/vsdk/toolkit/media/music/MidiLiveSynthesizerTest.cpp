#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/media/music/FakeSoundDevice.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiLiveSynthesizer.h"
#include "vsdk/toolkit/media/music/MidiSynthesizer.h"

/**
Gives the number of each frame while a key is pressed, and silence after it
*/
class CountingSynthesizer : public MidiSynthesizer
{
  public:
    long frame;
    BOOLEAN pressed;

    CountingSynthesizer() : frame(0), pressed(FALSE)
    {
    }

    virtual void reset(long)
    {
        frame = 0;
        pressed = FALSE;
    }

    virtual void processEvent(const MidiEvent &event)
    {
        pressed = event.isKeyPress();
    }

    virtual void setChannelAudible(int, BOOLEAN)
    {
    }

    virtual void render(short *samples, long firstFrame, long frames)
    {
        long i;
        for (i = 0; i < frames; i++)
        {
            frame++;
            samples[2 * (firstFrame + i)] = (short)(pressed ? frame : 0);
            samples[2 * (firstFrame + i) + 1] = (short)(pressed ? frame : 0);
        }
    }
};

TEST(MidiLiveSynthesizerTest, PlaysTheMessagesAndKeepsTheLastSamples)
{
    int i;

    // Arrange
    CountingSynthesizer synthesizer;
    FakeSoundDevice device(TRUE);
    MidiLiveSynthesizer engine(synthesizer, device);
    double wave[4];

    // Action
    const BOOLEAN openBefore = device.isOpen();
    engine.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 0, 60, 100));
    device.play(30);
    engine.readWave(wave, 4);

    // Assert: the wave goes around its samples, and ends in the last frame given
    EXPECT_FALSE(openBefore);
    EXPECT_TRUE(device.isOpen());
    EXPECT_EQ(30L * 441, synthesizer.frame);
    for (i = 0; i < 4; i++)
    {
        EXPECT_NEAR((30L * 441 - 3 + i) / 32768.0, wave[i], 1.0e-9);
    }
    engine.stop();
    engine.readWave(wave, 4);
    EXPECT_FALSE(device.isOpen());
    EXPECT_NEAR(0.0, wave[3], 1.0e-9);
}

TEST(MidiLiveSynthesizerTest, IsSilentWithoutADevice)
{
    // Arrange
    enum { SAMPLES = MidiLiveSynthesizer::WAVE_FRAMES + 100 };
    CountingSynthesizer synthesizer;
    FakeSoundDevice device(FALSE);
    MidiLiveSynthesizer engine(synthesizer, device);
    double wave[SAMPLES];

    // Action
    engine.processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 0, 60, 100));
    engine.readWave(wave, SAMPLES);

    // Assert
    EXPECT_NEAR(0.0, wave[0], 1.0e-9);
    EXPECT_NEAR(0.0, wave[SAMPLES - 1], 1.0e-9);
}

VITRAL_TEST_MAIN()
