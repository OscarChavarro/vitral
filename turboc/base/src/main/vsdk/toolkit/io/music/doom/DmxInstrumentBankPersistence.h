#ifndef __VSDK_DMX_INSTR_BANK_PERS__
#define __VSDK_DMX_INSTR_BANK_PERS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/GeneralMidi.h"

class FmInstrument;
class FmInstrumentBank;
class FmOperator;
class FmVoice;
class PersistenceElement;
class PersistenceLabel;

/**
Reads the instruments of the OPL music of DMX, the sound library of the Doom engine (the GENMIDI lump), as an
`FmInstrumentBank`: the header "#OPL_II#", the instruments of the 128 programs and of the 47 keys of the percussion, in
records of INSTRUMENT_SIZE bytes with little endian numbers, then their names, in records of NAME_SIZE characters.

What is of DMX stays here, and the bank has it already applied: DMX plays the notes an octave over MIDI, does not use
the level of the carriers, plays the key of PERCUSSION_NOTE in the percussion without a fixed note, and does not add
the offset of the voices to the fixed notes.

Each field is read on its own, inside the labels of its instrument, its voice and its operator, whose texts tell what
the registers say (`OplRegisterText`).

C++ port of Java's `vsdk.toolkit.io.music.doom.DmxInstrumentBankPersistence`.
C++ port note: without exceptions (Turbo C++ 3.0), NULL with the message of the IOException of the cpp port in
`outProblem` when the lump can not be read; NULL with `outProblem` unchanged when it does not start with the header.
*/
class DmxInstrumentBankPersistence
{
  public:
    enum { HEADER_SIZE = 8 };
    enum { INSTRUMENT_SIZE = 36 };
    enum { NAME_SIZE = 32 };
    enum { PERCUSSIONS = GeneralMidi::LAST_PERCUSSION_KEY - GeneralMidi::FIRST_PERCUSSION_KEY + 1 };
    /// The semitones from a note of DMX to the key of MIDI that sounds
    enum { OCTAVE_OF_DMX = 12 };
    /// The tuning of the second voice that is the same pitch as the first one, and its steps in a semitone
    enum { CENTERED_TUNING = 128 };
    static const double TUNING_STEPS;

  private:
    // The flags of the instruments that always play the same note, and of the ones that play their two voices
    enum { FIXED_NOTE = 0x0001 };
    enum { DOUBLE_VOICE = 0x0004 };
    enum { VOICES = 2 };
    enum { PERCUSSION_NOTE = 60 };
    /// The bits of the scaling of the level in the register that it shares with the level
    enum { SCALING_BITS = 0xC0 };
    enum { INSTRUMENTS = GeneralMidi::PROGRAMS + PERCUSSIONS };
    enum { NAMES_POSITION = HEADER_SIZE + INSTRUMENTS * INSTRUMENT_SIZE };
    static const char *const BANK_TYPE;
    static const char *const INSTRUMENTS_TYPE;
    static const char *const INSTRUMENT_TYPE;
    static const char *const VOICES_TYPE;
    static const char *const VOICE_TYPE;
    static const char *const OPERATOR_TYPE;
    static const char *const NAMES_TYPE;
    static const char *const REGISTER_TYPE;
    static const char *const FIELD_TYPE;

    DmxInstrumentBankPersistence();

    static BOOLEAN check(int status, String *outProblem);

    static FmInstrumentBank *importInstrumentBankFields(PersistenceElement &in, long length, long start,
                                                        String *outProblem);

    static BOOLEAN importNames(PersistenceElement &in, ArrayList<String> *outNames, String *outProblem);

    static FmInstrumentBank *importInstruments(PersistenceElement &in, const ArrayList<String> &names,
                                               String *outProblem);

    static BOOLEAN importInstrument(PersistenceElement &in, const String &name, int percussionKey,
                                    ArrayList<FmInstrument> *outInstruments, String *outProblem);

    /**
    The flags, the fine tuning, the fixed note and the two voices
    @param percussionKey the key that plays it in the channel of the percussion, or -1 for a program
    */
    static BOOLEAN importInstrumentFields(PersistenceElement &in, PersistenceLabel *instrumentLabel, const String &name,
                                          int percussionKey, ArrayList<FmInstrument> *outInstruments,
                                          String *outProblem);

    static String describeFlags(int flags);

    static BOOLEAN importVoice(PersistenceElement &in, BOOLEAN fixedNote, BOOLEAN played, ArrayList<FmVoice> *outVoices,
                               String *outProblem);

    /**
    The modulator, the register of the feedback, the carrier, a byte not used and the offset of the notes
    */
    static BOOLEAN importVoiceFields(PersistenceElement &in, BOOLEAN fixedNote, ArrayList<FmVoice> *outVoices,
                                     String *outProblem);

    static BOOLEAN importOperator(PersistenceElement &in, const char *name, BOOLEAN hasLevel, FmOperator *outOperator,
                                  String *outProblem);

    /**
    An operator from its bytes: the register 0x20, the 0x60, the 0x80, the 0xE0, and the two parts of the 0x40, the
    scaling and the level
    @param hasLevel false for the carriers, whose level DMX does not use
    */
    static BOOLEAN importOperatorFields(PersistenceElement &in, BOOLEAN hasLevel, FmOperator *outOperator,
                                        String *outProblem);

  public:
    /**
    The instruments of a lump, owned by the caller, or null when the lump does not start with the header. Throws
    java::IOException when the lump can not be read or is shorter than the instruments and their names.
    */
    static FmInstrumentBank *importInstrumentBank(PersistenceElement &in, long length, String *outProblem);
};

#endif
