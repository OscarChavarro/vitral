#ifndef __VSDK_MIDI_DEVICE_OUTPUT__
#define __VSDK_MIDI_DEVICE_OUTPUT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/media/music/MidiOutput.h"

class MidiEngine;
class MidiSequence;
class MidiSynthesizer;
class SoundDevice;

/**
A `MidiOutput` made of a synthesizer, and the device that asks for its samples

C++ port of Java's `vsdk.toolkit.media.music.MidiDeviceOutput`.
C++ port note: the synthesizer and the device are not owned: they must live as
long as the output and its engines.
*/
class MidiDeviceOutput : public MidiOutput
{
  private:
    String name;
    /// BORROW: synthesizer of the caller; must outlive this object; never deleted here.
    MidiSynthesizer &synthesizer;
    /// BORROW: sound device of the caller; must outlive this object; never deleted here.
    SoundDevice &device;

  public:
    MidiDeviceOutput(const String &inName, MidiSynthesizer &inSynthesizer, SoundDevice &inDevice);

    virtual String getName() const;

    /// OWN (return): new object; the caller deletes it.
    virtual MidiEngine *createEngine(const MidiSequence &sequence);
};

inline String MidiDeviceOutput::getName() const
{
    return name;
}

#endif
