#ifndef __VSDK_DMX_INSTRUMENT_BANK_PERSISTENCE__
#define __VSDK_DMX_INSTRUMENT_BANK_PERSISTENCE__

#include "java/lang/String.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"

class DoomLumpBytes;
class FmInstrument;
class FmInstrumentBank;
class FmOperator;
class FmVoice;
class PersistenceElement;

/**
Reads the instruments of the OPL music of DMX, the sound library of the Doom engine (the GENMIDI lump), as an
`FmInstrumentBank`: the header "#OPL_II#", the instruments of the 128 programs and of the 47 keys of the percussion, in
records of INSTRUMENT_SIZE bytes with little endian numbers, then their names, in records of NAME_SIZE characters.

What is of DMX stays here, and the bank has it already applied: DMX plays the notes an octave over MIDI, does not use
the level of the carriers, plays the key of PERCUSSION_NOTE in the percussion without a fixed note, and does not add
the offset of the voices to the fixed notes.

C++ port of Java's `vsdk.toolkit.io.music.doom.DmxInstrumentBankPersistence`.
*/
class DmxInstrumentBankPersistence
{
  public:
    static constexpr int HEADER_SIZE = 8;
    static constexpr int INSTRUMENT_SIZE = 36;
    static constexpr int NAME_SIZE = 32;
    static constexpr int PERCUSSIONS = GeneralMidi::LAST_PERCUSSION_KEY - GeneralMidi::FIRST_PERCUSSION_KEY + 1;
    /// The semitones from a note of DMX to the key of MIDI that sounds
    static constexpr int OCTAVE_OF_DMX = 12;
    /// The tuning of the second voice that is the same pitch as the first one, and its steps in a semitone
    static constexpr int CENTERED_TUNING = 128;
    static constexpr double TUNING_STEPS = 64.0;

  private:
    // The size of an operator and of a voice in the records
    static constexpr int OPERATOR_SIZE = 6;
    static constexpr int VOICE_SIZE = 16;
    // The flags of the instruments that always play the same note, and of the ones that play their two voices
    static constexpr int FIXED_NOTE = 0x0001;
    static constexpr int DOUBLE_VOICE = 0x0004;
    static constexpr int PERCUSSION_NOTE = 60;
    /// The bits of the scaling of the level in the register that it shares with the level
    static constexpr int SCALING_BITS = 0xC0;

    DmxInstrumentBankPersistence();

    /**
    An operator from its bytes: the register 0x20, the 0x60, the 0x80, the 0xE0, and the two parts of the 0x40, the
    scaling and the level
    @param hasLevel false for the carriers, whose level DMX does not use
    */
    static FmOperator readOperator(const DoomLumpBytes &lump, int position, bool hasLevel);

    /**
    The modulator, the feedback, the carrier, a byte not used and the offset of the notes (16 bits, signed)
    */
    static FmVoice readVoice(const DoomLumpBytes &lump, int position, bool fixedNote);

    /**
    An instrument: its flags (16 bits), the fine tuning, the fixed note, and its two voices
    */
    static FmInstrument readInstrument(const DoomLumpBytes &lump, int position, const java::String &name,
                                       bool percussion);

  public:
    /**
    The instruments of a lump, owned by the caller, or null when the lump does not start with the header. Throws
    java::IOException when the lump can not be read or is shorter than the instruments and their names.
    */
    static FmInstrumentBank *importInstrumentBank(PersistenceElement &in, int length);
};

#endif
