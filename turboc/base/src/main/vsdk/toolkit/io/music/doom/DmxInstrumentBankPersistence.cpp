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
static const char *const HEADER = "#OPL_II#";

BOOLEAN DmxInstrumentBankPersistence::check(int status, String *outProblem)
{
    if (status != PERSISTENCE_OK)
    {
        *outProblem = "DmxInstrumentBankPersistence: can not read the lump";
        return FALSE;
    }
    return TRUE;
}

FmInstrumentBank *DmxInstrumentBankPersistence::importInstrumentBank(PersistenceElement &in, long length,
                                                                     String *outProblem)
{
    long start = 0;
    PersistenceLabel *label;
    FmInstrumentBank *bank;

    if (length < HEADER_SIZE || !check(in.position(&start), outProblem))
    {
        return NULL;
    }
    label = in.startLabel(BANK_TYPE, "instrumentBank");
    bank = importInstrumentBankFields(in, length, start, outProblem);
    in.endLabel(label);
    return bank;
}

FmInstrumentBank *DmxInstrumentBankPersistence::importInstrumentBankFields(PersistenceElement &in, long length,
                                                                           long start, String *outProblem)
{
    ArrayList<String> names;
    String header;

    if (!check(in.readFixedSizeAsciiString(HEADER_SIZE, &header), outProblem) || !header.equals(HEADER))
    {
        return NULL;
    }
    if (length < (long)NAMES_POSITION + (long)INSTRUMENTS * NAME_SIZE)
    {
        *outProblem = "DmxInstrumentBankPersistence: shorter than the instruments and their names";
        return NULL;
    }
    // The names come last in the lump, and first here: the labels of the instruments have them
    if (!check(in.seek(start + NAMES_POSITION), outProblem) || !importNames(in, &names, outProblem) ||
        !check(in.seek(start + HEADER_SIZE), outProblem))
    {
        return NULL;
    }
    return importInstruments(in, names, outProblem);
}

BOOLEAN DmxInstrumentBankPersistence::importNames(PersistenceElement &in, ArrayList<String> *outNames,
                                                  String *outProblem)
{
    PersistenceLabel *namesLabel = in.startLabel(NAMES_TYPE, "names");
    BOOLEAN imported = TRUE;
    int i;

    for (i = 0; i < INSTRUMENTS && imported; i++)
    {
        String instrumentName;
        imported = check(in.readFixedSizeAsciiString(NAME_SIZE, &instrumentName), outProblem);
        outNames->add(instrumentName);
    }
    in.endLabel(namesLabel);
    return imported;
}

FmInstrumentBank *DmxInstrumentBankPersistence::importInstruments(PersistenceElement &in,
                                                                  const ArrayList<String> &names, String *outProblem)
{
    ArrayList<FmInstrument> programs;
    ArrayList<FmInstrument> percussions;
    PersistenceLabel *instrumentsLabel = in.startLabel(INSTRUMENTS_TYPE, "instruments");
    BOOLEAN imported = TRUE;
    int i;

    for (i = 0; i < INSTRUMENTS && imported; i++)
    {
        if (i >= GeneralMidi::PROGRAMS)
        {
            imported = importInstrument(in, names.get(i), GeneralMidi::FIRST_PERCUSSION_KEY + i - GeneralMidi::PROGRAMS,
                                        &percussions, outProblem);
        }
        else
        {
            imported = importInstrument(in, names.get(i), -1, &programs, outProblem);
        }
    }
    in.endLabel(instrumentsLabel);
    if (!imported)
    {
        return NULL;
    }
    return new FmInstrumentBank(programs, percussions, GeneralMidi::FIRST_PERCUSSION_KEY);
}

BOOLEAN DmxInstrumentBankPersistence::importInstrument(PersistenceElement &in, const String &name, int percussionKey,
                                                       ArrayList<FmInstrument> *outInstruments, String *outProblem)
{
    PersistenceLabel *instrumentLabel = in.startLabel(INSTRUMENT_TYPE, "instrument");
    const BOOLEAN imported =
        importInstrumentFields(in, instrumentLabel, name, percussionKey, outInstruments, outProblem);

    in.endLabel(instrumentLabel);
    return imported;
}

BOOLEAN DmxInstrumentBankPersistence::importInstrumentFields(PersistenceElement &in, PersistenceLabel *instrumentLabel,
                                                             const String &name, int percussionKey,
                                                             ArrayList<FmInstrument> *outInstruments,
                                                             String *outProblem)
{
    ArrayList<FmVoice> voices;
    PersistenceLabel *fieldLabel;
    PersistenceLabel *voicesLabel;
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
    instrumentLabel->setText(text);

    fieldLabel = in.startLabel(FIELD_TYPE, "flags");
    imported = check(in.readUInt16LE(&flags), outProblem);
    fieldLabel->setText(describeFlags((int)flags));
    in.endLabel(fieldLabel);
    if (!imported)
    {
        return FALSE;
    }
    const BOOLEAN noteFixed = (flags & FIXED_NOTE) != 0;
    const BOOLEAN doubleVoice = (flags & DOUBLE_VOICE) != 0;

    fieldLabel = in.startLabel(FIELD_TYPE, "fineTuning");
    imported = check(in.readUInt8(&fineTuning), outProblem);
    const double detune = (fineTuning - CENTERED_TUNING) / TUNING_STEPS;
    // As Java, which rounds the halves up
    text = String::valueOf(fineTuning);
    text += ": ";
    text += String::valueOf((long)Math::floor(100.0 * detune + 0.5));
    text += " cents in the second voice";
    fieldLabel->setText(text);
    in.endLabel(fieldLabel);
    if (!imported)
    {
        return FALSE;
    }

    fieldLabel = in.startLabel(FIELD_TYPE, "fixedNote");
    imported = check(in.readUInt8(&fixedNote), outProblem);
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
    fieldLabel->setText(text);
    in.endLabel(fieldLabel);
    if (!imported)
    {
        return FALSE;
    }

    voicesLabel = in.startLabel(VOICES_TYPE, "voices");
    for (i = 0; i < VOICES && imported; i++)
    {
        imported = importVoice(in, noteFixed, i == 0 || doubleVoice, &voices, outProblem);
    }
    in.endLabel(voicesLabel);
    if (!imported)
    {
        return FALSE;
    }
    outInstruments->add(FmInstrument(name, fixedKey, voices.get(0), voices.get(1), doubleVoice, detune));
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
                                                  ArrayList<FmVoice> *outVoices, String *outProblem)
{
    PersistenceLabel *voiceLabel = in.startLabel(VOICE_TYPE, "voice");
    BOOLEAN imported;

    voiceLabel->setText(played ? "played" : "not played");
    imported = importVoiceFields(in, fixedNote, outVoices, outProblem);
    in.endLabel(voiceLabel);
    return imported;
}

BOOLEAN DmxInstrumentBankPersistence::importVoiceFields(PersistenceElement &in, BOOLEAN fixedNote,
                                                        ArrayList<FmVoice> *outVoices, String *outProblem)
{
    FmOperator modulator;
    FmOperator carrier;
    PersistenceLabel *fieldLabel;
    String text;
    int feedback = 0;
    int unused = 0;
    int noteOffset = 0;
    BOOLEAN imported;

    if (!importOperator(in, "modulator", TRUE, &modulator, outProblem))
    {
        return FALSE;
    }

    fieldLabel = in.startLabel(REGISTER_TYPE, "feedback");
    imported = check(in.readUInt8(&feedback), outProblem);
    fieldLabel->setText(OplRegisterText::withByte(feedback, OplRegisterText::describeConnection(feedback)));
    in.endLabel(fieldLabel);
    if (!imported || !importOperator(in, "carrier", FALSE, &carrier, outProblem) ||
        !check(in.readUInt8(&unused), outProblem))
    {
        return FALSE;
    }

    fieldLabel = in.startLabel(FIELD_TYPE, "noteOffset");
    imported = check(in.readInt16LE(&noteOffset), outProblem);
    text = String::valueOf(noteOffset);
    text += fixedNote ? ": not used, the note is fixed" : " semitones";
    fieldLabel->setText(text);
    in.endLabel(fieldLabel);
    if (!imported)
    {
        return FALSE;
    }
    outVoices->add(OplRegisters::voiceOf(modulator, carrier, feedback, (fixedNote ? 0 : noteOffset) + OCTAVE_OF_DMX));
    return TRUE;
}

BOOLEAN DmxInstrumentBankPersistence::importOperator(PersistenceElement &in, const char *name, BOOLEAN hasLevel,
                                                     FmOperator *outOperator, String *outProblem)
{
    PersistenceLabel *operatorLabel = in.startLabel(OPERATOR_TYPE, name);
    const BOOLEAN imported = importOperatorFields(in, hasLevel, outOperator, outProblem);

    in.endLabel(operatorLabel);
    return imported;
}

BOOLEAN DmxInstrumentBankPersistence::importOperatorFields(PersistenceElement &in, BOOLEAN hasLevel,
                                                           FmOperator *outOperator, String *outProblem)
{
    PersistenceLabel *registerLabel;
    String text;
    int tremoloVibrato = 0;
    int attackDecay = 0;
    int sustainRelease = 0;
    int waveform = 0;
    int scale = 0;
    int level = 0;
    BOOLEAN imported;

    registerLabel = in.startLabel(REGISTER_TYPE, "tremoloVibrato");
    imported = check(in.readUInt8(&tremoloVibrato), outProblem);
    registerLabel->setText(OplRegisterText::withByte(tremoloVibrato, OplRegisterText::describeFlags(tremoloVibrato)));
    in.endLabel(registerLabel);
    if (!imported)
    {
        return FALSE;
    }

    registerLabel = in.startLabel(REGISTER_TYPE, "attackDecay");
    imported = check(in.readUInt8(&attackDecay), outProblem);
    registerLabel->setText(
        OplRegisterText::withByte(attackDecay, OplRegisterText::describeAttackAndDecay(attackDecay)));
    in.endLabel(registerLabel);
    if (!imported)
    {
        return FALSE;
    }

    registerLabel = in.startLabel(REGISTER_TYPE, "sustainRelease");
    imported = check(in.readUInt8(&sustainRelease), outProblem);
    registerLabel->setText(
        OplRegisterText::withByte(sustainRelease, OplRegisterText::describeSustainAndRelease(sustainRelease)));
    in.endLabel(registerLabel);
    if (!imported)
    {
        return FALSE;
    }

    registerLabel = in.startLabel(REGISTER_TYPE, "waveform");
    imported = check(in.readUInt8(&waveform), outProblem);
    registerLabel->setText(OplRegisterText::withByte(waveform, OplRegisterText::describeWaveform(waveform)));
    in.endLabel(registerLabel);
    if (!imported)
    {
        return FALSE;
    }

    registerLabel = in.startLabel(REGISTER_TYPE, "scale");
    imported = check(in.readUInt8(&scale), outProblem);
    registerLabel->setText(OplRegisterText::withByte(scale, OplRegisterText::describeScaling(scale)));
    in.endLabel(registerLabel);
    if (!imported)
    {
        return FALSE;
    }

    registerLabel = in.startLabel(REGISTER_TYPE, "level");
    imported = check(in.readUInt8(&level), outProblem);
    text = OplRegisterText::describeLevel(level);
    if (!hasLevel)
    {
        text += ", not used";
    }
    registerLabel->setText(OplRegisterText::withByte(level, text));
    in.endLabel(registerLabel);
    if (!imported)
    {
        return FALSE;
    }
    *outOperator =
        OplRegisters::operatorOf(tremoloVibrato, (scale & SCALING_BITS) | (hasLevel ? level & ~SCALING_BITS : 0),
                                 attackDecay, sustainRelease, waveform);
    return TRUE;
}
