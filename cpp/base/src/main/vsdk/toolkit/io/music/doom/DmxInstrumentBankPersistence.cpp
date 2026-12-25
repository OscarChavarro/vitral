#include "java/io/IOException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceLabel.h"
#include "vsdk/toolkit/io/music/doom/DmxInstrumentBankPersistence.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisterText.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"

namespace
{

/// BORROW: string constant; never deleted.
const char *const HEADER = "#OPL_II#";

} // namespace

constexpr int DmxInstrumentBankPersistence::HEADER_SIZE;
constexpr int DmxInstrumentBankPersistence::INSTRUMENT_SIZE;
constexpr int DmxInstrumentBankPersistence::NAME_SIZE;
constexpr int DmxInstrumentBankPersistence::PERCUSSIONS;
constexpr int DmxInstrumentBankPersistence::OCTAVE_OF_DMX;
constexpr int DmxInstrumentBankPersistence::CENTERED_TUNING;
constexpr double DmxInstrumentBankPersistence::TUNING_STEPS;
constexpr int DmxInstrumentBankPersistence::FIXED_NOTE;
constexpr int DmxInstrumentBankPersistence::DOUBLE_VOICE;
constexpr int DmxInstrumentBankPersistence::VOICES;
constexpr int DmxInstrumentBankPersistence::PERCUSSION_NOTE;
constexpr int DmxInstrumentBankPersistence::SCALING_BITS;
constexpr int DmxInstrumentBankPersistence::INSTRUMENTS;
constexpr int DmxInstrumentBankPersistence::NAMES_POSITION;
constexpr const char *DmxInstrumentBankPersistence::BANK_TYPE;
constexpr const char *DmxInstrumentBankPersistence::INSTRUMENTS_TYPE;
constexpr const char *DmxInstrumentBankPersistence::INSTRUMENT_TYPE;
constexpr const char *DmxInstrumentBankPersistence::VOICES_TYPE;
constexpr const char *DmxInstrumentBankPersistence::VOICE_TYPE;
constexpr const char *DmxInstrumentBankPersistence::OPERATOR_TYPE;
constexpr const char *DmxInstrumentBankPersistence::NAMES_TYPE;
constexpr const char *DmxInstrumentBankPersistence::REGISTER_TYPE;
constexpr const char *DmxInstrumentBankPersistence::FIELD_TYPE;

void DmxInstrumentBankPersistence::check(int status)
{
    if (status != PERSISTENCE_OK)
    {
        throw java::IOException("DmxInstrumentBankPersistence: can not read the lump");
    }
}

FmInstrumentBank *DmxInstrumentBankPersistence::importInstrumentBank(PersistenceElement &in, int length)
{
    if (length < HEADER_SIZE)
    {
        return nullptr;
    }
    long start = 0;
    check(in.position(&start));
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef = in.startLabel(BANK_TYPE, "instrumentBank");
    /// OWN: returned to the caller.
    FmInstrumentBank *bank = nullptr;
    try
    {
        bank = importInstrumentBankFields(in, length, start);
    }
    catch (...)
    {
        in.endLabel(labelRef);
        throw;
    }
    in.endLabel(labelRef);
    return bank;
}

FmInstrumentBank *DmxInstrumentBankPersistence::importInstrumentBankFields(PersistenceElement &in, int length,
                                                                           long start)
{
    java::String header;
    check(in.readFixedSizeAsciiString(HEADER_SIZE, &header));
    if (!header.equals(HEADER))
    {
        return nullptr;
    }
    if (length < NAMES_POSITION + INSTRUMENTS * NAME_SIZE)
    {
        throw java::IOException("DmxInstrumentBankPersistence: shorter than the instruments and their names");
    }
    // The names come last in the lump, and first here: the labels of the instruments have them
    check(in.seek(start + NAMES_POSITION));
    const java::ArrayList<java::String> names = importNames(in);
    check(in.seek(start + HEADER_SIZE));
    return importInstruments(in, names);
}

java::ArrayList<java::String> DmxInstrumentBankPersistence::importNames(PersistenceElement &in)
{
    java::ArrayList<java::String> names;
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *namesLabelRef = in.startLabel(NAMES_TYPE, "names");
    try
    {
        for (int i = 0; i < INSTRUMENTS; i++)
        {
            java::String instrumentName;
            check(in.readFixedSizeAsciiString(NAME_SIZE, &instrumentName));
            names.add(instrumentName);
        }
    }
    catch (...)
    {
        in.endLabel(namesLabelRef);
        throw;
    }
    in.endLabel(namesLabelRef);
    return names;
}

FmInstrumentBank *DmxInstrumentBankPersistence::importInstruments(PersistenceElement &in,
                                                                  const java::ArrayList<java::String> &names)
{
    java::ArrayList<FmInstrument> programs;
    java::ArrayList<FmInstrument> percussions;
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *instrumentsLabelRef = in.startLabel(INSTRUMENTS_TYPE, "instruments");
    try
    {
        for (int i = 0; i < INSTRUMENTS; i++)
        {
            const bool percussion = i >= GeneralMidi::PROGRAMS;
            const int percussionKey = percussion ? GeneralMidi::FIRST_PERCUSSION_KEY + i - GeneralMidi::PROGRAMS : -1;
            const FmInstrument instrument = importInstrument(in, names.get(i), percussionKey);
            (percussion ? percussions : programs).add(instrument);
        }
    }
    catch (...)
    {
        in.endLabel(instrumentsLabelRef);
        throw;
    }
    in.endLabel(instrumentsLabelRef);
    return new FmInstrumentBank(programs, percussions, GeneralMidi::FIRST_PERCUSSION_KEY);
}

FmInstrument DmxInstrumentBankPersistence::importInstrument(PersistenceElement &in, const java::String &name,
                                                            int percussionKey)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *instrumentLabelRef = in.startLabel(INSTRUMENT_TYPE, "instrument");
    try
    {
        const FmInstrument instrument = importInstrumentFields(in, instrumentLabelRef, name, percussionKey);
        in.endLabel(instrumentLabelRef);
        return instrument;
    }
    catch (...)
    {
        in.endLabel(instrumentLabelRef);
        throw;
    }
}

FmInstrument DmxInstrumentBankPersistence::importInstrumentFields(PersistenceElement &in,
                                                                  PersistenceLabel *instrumentLabelRef,
                                                                  const java::String &name, int percussionKey)
{
    instrumentLabelRef->setText(percussionKey >= 0 ? name + ", percussion key " + java::String::valueOf(percussionKey)
                                                : name);
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *flagsLabelRef = in.startLabel(FIELD_TYPE, "flags");
    int flags = 0;
    check(in.readUInt16LE(&flags));
    flagsLabelRef->setText(describeFlags(flags));
    in.endLabel(flagsLabelRef);
    const bool noteFixed = (flags & FIXED_NOTE) != 0;
    const bool doubleVoice = (flags & DOUBLE_VOICE) != 0;

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *fineTuningLabelRef = in.startLabel(FIELD_TYPE, "fineTuning");
    int fineTuning = 0;
    check(in.readUInt8(&fineTuning));
    const double detune = (fineTuning - CENTERED_TUNING) / TUNING_STEPS;
    // As Java, which rounds the halves up
    const long cents = static_cast<long>(java::Math::floor(100.0 * detune + 0.5));
    fineTuningLabelRef->setText(java::String::valueOf(fineTuning) + ": " + java::String::valueOf(cents) +
                             " cents in the second voice");
    in.endLabel(fineTuningLabelRef);

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *fixedNoteLabelRef = in.startLabel(FIELD_TYPE, "fixedNote");
    int fixedNote = 0;
    check(in.readUInt8(&fixedNote));
    fixedNoteLabelRef->setText(java::String::valueOf(fixedNote) +
                            (noteFixed ? ": " + GeneralMidi::getNoteName(fixedNote) : java::String(": not used")));
    in.endLabel(fixedNoteLabelRef);

    java::ArrayList<FmVoice> voices;
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *voicesLabelRef = in.startLabel(VOICES_TYPE, "voices");
    try
    {
        for (int i = 0; i < VOICES; i++)
        {
            const FmVoice voice = importVoice(in, noteFixed, i == 0 || doubleVoice);
            voices.add(voice);
        }
    }
    catch (...)
    {
        in.endLabel(voicesLabelRef);
        throw;
    }
    in.endLabel(voicesLabelRef);
    int fixedKey = percussionKey >= 0 ? PERCUSSION_NOTE : FmInstrument::NO_FIXED_KEY;
    if (noteFixed)
    {
        fixedKey = fixedNote;
    }
    return FmInstrument(name, fixedKey, voices.get(0), voices.get(1), doubleVoice, detune);
}

java::String DmxInstrumentBankPersistence::describeFlags(int flags)
{
    return java::String::valueOf(flags) + ": " + ((flags & DOUBLE_VOICE) != 0 ? "two voices" : "one voice") +
           ((flags & FIXED_NOTE) != 0 ? ", fixed note" : "");
}

FmVoice DmxInstrumentBankPersistence::importVoice(PersistenceElement &in, bool fixedNote, bool played)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *voiceLabelRef = in.startLabel(VOICE_TYPE, "voice");
    voiceLabelRef->setText(played ? "played" : "not played");
    try
    {
        const FmVoice voice = importVoiceFields(in, fixedNote);
        in.endLabel(voiceLabelRef);
        return voice;
    }
    catch (...)
    {
        in.endLabel(voiceLabelRef);
        throw;
    }
}

FmVoice DmxInstrumentBankPersistence::importVoiceFields(PersistenceElement &in, bool fixedNote)
{
    const FmOperator modulator = importOperator(in, "modulator", true);

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *feedbackLabelRef = in.startLabel(REGISTER_TYPE, "feedback");
    int feedback = 0;
    check(in.readUInt8(&feedback));
    feedbackLabelRef->setText(OplRegisterText::withByte(feedback, OplRegisterText::describeConnection(feedback)));
    in.endLabel(feedbackLabelRef);

    const FmOperator carrier = importOperator(in, "carrier", false);
    int unused = 0;
    check(in.readUInt8(&unused));

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *noteOffsetLabelRef = in.startLabel(FIELD_TYPE, "noteOffset");
    int noteOffset = 0;
    check(in.readInt16LE(&noteOffset));
    noteOffsetLabelRef->setText(java::String::valueOf(noteOffset) +
                             (fixedNote ? ": not used, the note is fixed" : " semitones"));
    in.endLabel(noteOffsetLabelRef);
    return OplRegisters::voiceOf(modulator, carrier, feedback, (fixedNote ? 0 : noteOffset) + OCTAVE_OF_DMX);
}

FmOperator DmxInstrumentBankPersistence::importOperator(PersistenceElement &in, const char *nameRef, bool hasLevel)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *operatorLabelRef = in.startLabel(OPERATOR_TYPE, nameRef);
    try
    {
        const FmOperator data = importOperatorFields(in, hasLevel);
        in.endLabel(operatorLabelRef);
        return data;
    }
    catch (...)
    {
        in.endLabel(operatorLabelRef);
        throw;
    }
}

FmOperator DmxInstrumentBankPersistence::importOperatorFields(PersistenceElement &in, bool hasLevel)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *flagsLabelRef = in.startLabel(REGISTER_TYPE, "tremoloVibrato");
    int tremoloVibrato = 0;
    check(in.readUInt8(&tremoloVibrato));
    flagsLabelRef->setText(OplRegisterText::withByte(tremoloVibrato, OplRegisterText::describeFlags(tremoloVibrato)));
    in.endLabel(flagsLabelRef);

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *attackLabelRef = in.startLabel(REGISTER_TYPE, "attackDecay");
    int attackDecay = 0;
    check(in.readUInt8(&attackDecay));
    attackLabelRef->setText(OplRegisterText::withByte(attackDecay, OplRegisterText::describeAttackAndDecay(attackDecay)));
    in.endLabel(attackLabelRef);

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *sustainLabelRef = in.startLabel(REGISTER_TYPE, "sustainRelease");
    int sustainRelease = 0;
    check(in.readUInt8(&sustainRelease));
    sustainLabelRef->setText(
        OplRegisterText::withByte(sustainRelease, OplRegisterText::describeSustainAndRelease(sustainRelease)));
    in.endLabel(sustainLabelRef);

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *waveformLabelRef = in.startLabel(REGISTER_TYPE, "waveform");
    int waveform = 0;
    check(in.readUInt8(&waveform));
    waveformLabelRef->setText(OplRegisterText::withByte(waveform, OplRegisterText::describeWaveform(waveform)));
    in.endLabel(waveformLabelRef);

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *scaleLabelRef = in.startLabel(REGISTER_TYPE, "scale");
    int scale = 0;
    check(in.readUInt8(&scale));
    scaleLabelRef->setText(OplRegisterText::withByte(scale, OplRegisterText::describeScaling(scale)));
    in.endLabel(scaleLabelRef);

    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *levelLabelRef = in.startLabel(REGISTER_TYPE, "level");
    int level = 0;
    check(in.readUInt8(&level));
    levelLabelRef->setText(
        OplRegisterText::withByte(level, OplRegisterText::describeLevel(level) + (hasLevel ? "" : ", not used")));
    in.endLabel(levelLabelRef);
    return OplRegisters::operatorOf(tremoloVibrato, (scale & SCALING_BITS) | (hasLevel ? level & ~SCALING_BITS : 0),
                                    attackDecay, sustainRelease, waveform);
}
