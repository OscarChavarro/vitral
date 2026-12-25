#include "vsdk/toolkit/common/VSDK.h"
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

const double DmxInstrumentBankPersistence::TUNING_STEPS = 64.0;
const char *const DmxInstrumentBankPersistence::BANK_TYPE = "vsdk.toolkit.media.music.synthesis.FmInstrumentBank";
const char *const DmxInstrumentBankPersistence::INSTRUMENTS_TYPE = "vsdk.toolkit.media.music.synthesis.FmInstrument[]";
const char *const DmxInstrumentBankPersistence::INSTRUMENT_TYPE = "vsdk.toolkit.media.music.synthesis.FmInstrument";
const char *const DmxInstrumentBankPersistence::VOICES_TYPE = "vsdk.toolkit.media.music.synthesis.FmVoice[]";
const char *const DmxInstrumentBankPersistence::VOICE_TYPE = "vsdk.toolkit.media.music.synthesis.FmVoice";
const char *const DmxInstrumentBankPersistence::OPERATOR_TYPE = "vsdk.toolkit.media.music.synthesis.FmOperator";
const char *const DmxInstrumentBankPersistence::NAMES_TYPE = "java.lang.String[]";
const char *const DmxInstrumentBankPersistence::REGISTER_TYPE = "oplRegister";
const char *const DmxInstrumentBankPersistence::FIELD_TYPE = "instrumentField";
/// BORROW: string constant; never deleted.
static const char *const HEADER = "#OPL_II#";

BOOLEAN DmxInstrumentBankPersistence::check(int status, String *outProblemRef)
{
    if (status != PERSISTENCE_OK)
    {
        *outProblemRef = "DmxInstrumentBankPersistence: can not read the lump";
        return FALSE;
    }
    return TRUE;
}

FmInstrumentBank *DmxInstrumentBankPersistence::importInstrumentBank(PersistenceElement &in, long length,
                                                                     String *outProblemRef)
{
    long start = 0;
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef;
    /// OWN: returned to the caller.
    FmInstrumentBank *bank;

    if (length < HEADER_SIZE || !check(in.position(&start), outProblemRef))
    {
        return NULL;
    }
    labelRef = in.startLabel(BANK_TYPE, "instrumentBank");
    bank = importInstrumentBankFields(in, length, start, outProblemRef);
    in.endLabel(labelRef);
    return bank;
}

FmInstrumentBank *DmxInstrumentBankPersistence::importInstrumentBankFields(PersistenceElement &in, long length,
                                                                           long start, String *outProblemRef)
{
    ArrayList<String> names;
    String header;

    if (!check(in.readFixedSizeAsciiString(HEADER_SIZE, &header), outProblemRef) || !header.equals(HEADER))
    {
        return NULL;
    }
    if (length < (long)NAMES_POSITION + (long)INSTRUMENTS * NAME_SIZE)
    {
        *outProblemRef = "DmxInstrumentBankPersistence: shorter than the instruments and their names";
        return NULL;
    }
    // The names come last in the lump, and first here: the labels of the instruments have them
    if (!check(in.seek(start + NAMES_POSITION), outProblemRef) || !importNames(in, &names, outProblemRef) ||
        !check(in.seek(start + HEADER_SIZE), outProblemRef))
    {
        return NULL;
    }
    return importInstruments(in, names, outProblemRef);
}

BOOLEAN DmxInstrumentBankPersistence::importNames(PersistenceElement &in, ArrayList<String> *outNamesRef,
                                                  String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *namesLabelRef = in.startLabel(NAMES_TYPE, "names");
    BOOLEAN imported = TRUE;
    int i;

    for (i = 0; i < INSTRUMENTS && imported; i++)
    {
        String instrumentName;
        imported = check(in.readFixedSizeAsciiString(NAME_SIZE, &instrumentName), outProblemRef);
        outNamesRef->add(instrumentName);
    }
    in.endLabel(namesLabelRef);
    return imported;
}

FmInstrumentBank *DmxInstrumentBankPersistence::importInstruments(PersistenceElement &in,
                                                                  const ArrayList<String> &names, String *outProblemRef)
{
    ArrayList<FmInstrument> programs;
    ArrayList<FmInstrument> percussions;
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *instrumentsLabelRef = in.startLabel(INSTRUMENTS_TYPE, "instruments");
    BOOLEAN imported = TRUE;
    int i;

    for (i = 0; i < INSTRUMENTS && imported; i++)
    {
        if (i >= GeneralMidi::PROGRAMS)
        {
            imported = importInstrument(in, names.get(i), GeneralMidi::FIRST_PERCUSSION_KEY + i - GeneralMidi::PROGRAMS,
                                        &percussions, outProblemRef);
        }
        else
        {
            imported = importInstrument(in, names.get(i), -1, &programs, outProblemRef);
        }
    }
    in.endLabel(instrumentsLabelRef);
    if (!imported)
    {
        return NULL;
    }
    return new FmInstrumentBank(programs, percussions, GeneralMidi::FIRST_PERCUSSION_KEY);
}

BOOLEAN DmxInstrumentBankPersistence::importInstrument(PersistenceElement &in, const String &name, int percussionKey,
                                                       ArrayList<FmInstrument> *outInstrumentsRef, String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *instrumentLabelRef = in.startLabel(INSTRUMENT_TYPE, "instrument");
    const BOOLEAN imported =
        importInstrumentFields(in, instrumentLabelRef, name, percussionKey, outInstrumentsRef, outProblemRef);

    in.endLabel(instrumentLabelRef);
    return imported;
}

BOOLEAN DmxInstrumentBankPersistence::importInstrumentFields(PersistenceElement &in, PersistenceLabel *instrumentLabelRef,
                                                             const String &name, int percussionKey,
                                                             ArrayList<FmInstrument> *outInstrumentsRef,
                                                             String *outProblemRef)
{
    ArrayList<FmVoice> voices;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *fieldLabelRef;
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *voicesLabelRef;
    String text(name);
    long flags = 0;
    int fineTuning = 0;
    int fixedNote = 0;
    int fixedKey = FmInstrument::NO_FIXED_KEY;
    BOOLEAN imported;
    int i;

    if (percussionKey >= 0)
    {
        text += ", percussion key ";
        text += String::valueOf(percussionKey);
        fixedKey = PERCUSSION_NOTE;
    }
    instrumentLabelRef->setText(text);

    fieldLabelRef = in.startLabel(FIELD_TYPE, "flags");
    imported = check(in.readUInt16LE(&flags), outProblemRef);
    fieldLabelRef->setText(describeFlags((int)flags));
    in.endLabel(fieldLabelRef);
    if (!imported)
    {
        return FALSE;
    }
    const BOOLEAN noteFixed = (flags & FIXED_NOTE) != 0;
    const BOOLEAN doubleVoice = (flags & DOUBLE_VOICE) != 0;

    fieldLabelRef = in.startLabel(FIELD_TYPE, "fineTuning");
    imported = check(in.readUInt8(&fineTuning), outProblemRef);
    const double detune = (fineTuning - CENTERED_TUNING) / TUNING_STEPS;
    // As Java, which rounds the halves up
    text = String::valueOf(fineTuning);
    text += ": ";
    text += String::valueOf((long)Math::floor(100.0 * detune + 0.5));
    text += " cents in the second voice";
    fieldLabelRef->setText(text);
    in.endLabel(fieldLabelRef);
    if (!imported)
    {
        return FALSE;
    }

    fieldLabelRef = in.startLabel(FIELD_TYPE, "fixedNote");
    imported = check(in.readUInt8(&fixedNote), outProblemRef);
    text = String::valueOf(fixedNote);
    if (noteFixed)
    {
        text += ": ";
        text += GeneralMidi::getNoteName(fixedNote);
        fixedKey = fixedNote;
    }
    else
    {
        text += ": not used";
    }
    fieldLabelRef->setText(text);
    in.endLabel(fieldLabelRef);
    if (!imported)
    {
        return FALSE;
    }

    voicesLabelRef = in.startLabel(VOICES_TYPE, "voices");
    for (i = 0; i < VOICES && imported; i++)
    {
        imported = importVoice(in, noteFixed, i == 0 || doubleVoice, &voices, outProblemRef);
    }
    in.endLabel(voicesLabelRef);
    if (!imported)
    {
        return FALSE;
    }
    outInstrumentsRef->add(FmInstrument(name, fixedKey, voices.get(0), voices.get(1), doubleVoice, detune));
    return TRUE;
}

String DmxInstrumentBankPersistence::describeFlags(int flags)
{
    String text = String::valueOf(flags);

    text += (flags & DOUBLE_VOICE) != 0 ? ": two voices" : ": one voice";
    if ((flags & FIXED_NOTE) != 0)
    {
        text += ", fixed note";
    }
    return text;
}

BOOLEAN DmxInstrumentBankPersistence::importVoice(PersistenceElement &in, BOOLEAN fixedNote, BOOLEAN played,
                                                  ArrayList<FmVoice> *outVoicesRef, String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *voiceLabelRef = in.startLabel(VOICE_TYPE, "voice");
    BOOLEAN imported;

    voiceLabelRef->setText(played ? "played" : "not played");
    imported = importVoiceFields(in, fixedNote, outVoicesRef, outProblemRef);
    in.endLabel(voiceLabelRef);
    return imported;
}

BOOLEAN DmxInstrumentBankPersistence::importVoiceFields(PersistenceElement &in, BOOLEAN fixedNote,
                                                        ArrayList<FmVoice> *outVoicesRef, String *outProblemRef)
{
    FmOperator modulator;
    FmOperator carrier;
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *fieldLabelRef;
    String text;
    int feedback = 0;
    int unused = 0;
    int noteOffset = 0;
    BOOLEAN imported;

    if (!importOperator(in, "modulator", TRUE, &modulator, outProblemRef))
    {
        return FALSE;
    }

    fieldLabelRef = in.startLabel(REGISTER_TYPE, "feedback");
    imported = check(in.readUInt8(&feedback), outProblemRef);
    fieldLabelRef->setText(OplRegisterText::withByte(feedback, OplRegisterText::describeConnection(feedback)));
    in.endLabel(fieldLabelRef);
    if (!imported || !importOperator(in, "carrier", FALSE, &carrier, outProblemRef) ||
        !check(in.readUInt8(&unused), outProblemRef))
    {
        return FALSE;
    }

    fieldLabelRef = in.startLabel(FIELD_TYPE, "noteOffset");
    imported = check(in.readInt16LE(&noteOffset), outProblemRef);
    text = String::valueOf(noteOffset);
    text += fixedNote ? ": not used, the note is fixed" : " semitones";
    fieldLabelRef->setText(text);
    in.endLabel(fieldLabelRef);
    if (!imported)
    {
        return FALSE;
    }
    outVoicesRef->add(OplRegisters::voiceOf(modulator, carrier, feedback, (fixedNote ? 0 : noteOffset) + OCTAVE_OF_DMX));
    return TRUE;
}

BOOLEAN DmxInstrumentBankPersistence::importOperator(PersistenceElement &in, const char *nameRef, BOOLEAN hasLevel,
                                                     FmOperator *outOperatorRef, String *outProblemRef)
{
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *operatorLabelRef = in.startLabel(OPERATOR_TYPE, nameRef);
    const BOOLEAN imported = importOperatorFields(in, hasLevel, outOperatorRef, outProblemRef);

    in.endLabel(operatorLabelRef);
    return imported;
}

BOOLEAN DmxInstrumentBankPersistence::importOperatorFields(PersistenceElement &in, BOOLEAN hasLevel,
                                                           FmOperator *outOperatorRef, String *outProblemRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *registerLabelRef;
    String text;
    int tremoloVibrato = 0;
    int attackDecay = 0;
    int sustainRelease = 0;
    int waveform = 0;
    int scale = 0;
    int level = 0;
    BOOLEAN imported;

    registerLabelRef = in.startLabel(REGISTER_TYPE, "tremoloVibrato");
    imported = check(in.readUInt8(&tremoloVibrato), outProblemRef);
    registerLabelRef->setText(OplRegisterText::withByte(tremoloVibrato, OplRegisterText::describeFlags(tremoloVibrato)));
    in.endLabel(registerLabelRef);
    if (!imported)
    {
        return FALSE;
    }

    registerLabelRef = in.startLabel(REGISTER_TYPE, "attackDecay");
    imported = check(in.readUInt8(&attackDecay), outProblemRef);
    registerLabelRef->setText(
        OplRegisterText::withByte(attackDecay, OplRegisterText::describeAttackAndDecay(attackDecay)));
    in.endLabel(registerLabelRef);
    if (!imported)
    {
        return FALSE;
    }

    registerLabelRef = in.startLabel(REGISTER_TYPE, "sustainRelease");
    imported = check(in.readUInt8(&sustainRelease), outProblemRef);
    registerLabelRef->setText(
        OplRegisterText::withByte(sustainRelease, OplRegisterText::describeSustainAndRelease(sustainRelease)));
    in.endLabel(registerLabelRef);
    if (!imported)
    {
        return FALSE;
    }

    registerLabelRef = in.startLabel(REGISTER_TYPE, "waveform");
    imported = check(in.readUInt8(&waveform), outProblemRef);
    registerLabelRef->setText(OplRegisterText::withByte(waveform, OplRegisterText::describeWaveform(waveform)));
    in.endLabel(registerLabelRef);
    if (!imported)
    {
        return FALSE;
    }

    registerLabelRef = in.startLabel(REGISTER_TYPE, "scale");
    imported = check(in.readUInt8(&scale), outProblemRef);
    registerLabelRef->setText(OplRegisterText::withByte(scale, OplRegisterText::describeScaling(scale)));
    in.endLabel(registerLabelRef);
    if (!imported)
    {
        return FALSE;
    }

    registerLabelRef = in.startLabel(REGISTER_TYPE, "level");
    imported = check(in.readUInt8(&level), outProblemRef);
    text = OplRegisterText::describeLevel(level);
    if (!hasLevel)
    {
        text += ", not used";
    }
    registerLabelRef->setText(OplRegisterText::withByte(level, text));
    in.endLabel(registerLabelRef);
    if (!imported)
    {
        return FALSE;
    }
    *outOperatorRef =
        OplRegisters::operatorOf(tremoloVibrato, (scale & SCALING_BITS) | (hasLevel ? level & ~SCALING_BITS : 0),
                                 attackDecay, sustainRelease, waveform);
    return TRUE;
}
