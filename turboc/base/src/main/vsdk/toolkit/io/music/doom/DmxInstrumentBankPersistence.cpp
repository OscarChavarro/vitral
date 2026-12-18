#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/music/doom/DmxInstrumentBankPersistence.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"

const double DmxInstrumentBankPersistence::TUNING_STEPS = 64.0;

FmOperator DmxInstrumentBankPersistence::readOperator(const DoomLumpBytes &lump, long position, BOOLEAN hasLevel)
{
    const int scaling = (int)lump.readUnsignedByte(position + 4) & SCALING_BITS;
    int level = 0;

    if (hasLevel)
    {
        level = (int)lump.readUnsignedByte(position + 5) & ~SCALING_BITS;
    }
    return OplRegisters::operatorOf((int)lump.readUnsignedByte(position), scaling | level,
                                    (int)lump.readUnsignedByte(position + 1), (int)lump.readUnsignedByte(position + 2),
                                    (int)lump.readUnsignedByte(position + 3));
}

FmVoice DmxInstrumentBankPersistence::readVoice(const DoomLumpBytes &lump, long position, BOOLEAN fixedNote)
{
    const FmOperator modulator = readOperator(lump, position, TRUE);
    const FmOperator carrier = readOperator(lump, position + OPERATOR_SIZE + 1, FALSE);
    int noteOffset = 0;

    if (!fixedNote)
    {
        noteOffset = (int)lump.readShort(position + VOICE_SIZE - 2);
    }
    return OplRegisters::voiceOf(modulator, carrier, (int)lump.readUnsignedByte(position + OPERATOR_SIZE),
                                 noteOffset + OCTAVE_OF_DMX);
}

FmInstrument DmxInstrumentBankPersistence::readInstrument(const DoomLumpBytes &lump, long position, const String &name,
                                                          BOOLEAN percussion)
{
    const int flags = (int)lump.readShort(position);
    const BOOLEAN fixedNote = (flags & FIXED_NOTE) != 0;
    const FmVoice firstVoice = readVoice(lump, position + 4, fixedNote);
    const FmVoice secondVoice = readVoice(lump, position + 4 + VOICE_SIZE, fixedNote);
    int fixedKey = FmInstrument::NO_FIXED_KEY;

    if (percussion)
    {
        fixedKey = PERCUSSION_NOTE;
    }
    if (fixedNote)
    {
        fixedKey = (int)lump.readUnsignedByte(position + 3);
    }
    return FmInstrument(name, fixedKey, firstVoice, secondVoice, (flags & DOUBLE_VOICE) != 0,
                        (lump.readUnsignedByte(position + 2) - CENTERED_TUNING) / TUNING_STEPS);
}

FmInstrumentBank *DmxInstrumentBankPersistence::importInstrumentBank(PersistenceElement &in, long length,
                                                                     String *outProblem)
{
    String problem;
    const DoomLumpBytes lump(in, length, "DmxInstrumentBankPersistence",
                             "vsdk.toolkit.media.music.synthesis.FmInstrumentBank", "instruments", &problem);
    const long count = GeneralMidi::PROGRAMS + PERCUSSIONS;
    const long names = HEADER_SIZE + count * INSTRUMENT_SIZE;
    ArrayList<FmInstrument> programs;
    ArrayList<FmInstrument> percussions;
    long i;

    if (lump.hasFailed())
    {
        *outProblem = problem;
        return NULL;
    }
    if (lump.size() < HEADER_SIZE || !lump.readText(0, HEADER_SIZE).equals("#OPL_II#"))
    {
        return NULL;
    }
    if (lump.size() < names + count * NAME_SIZE)
    {
        lump.fail("shorter than the instruments and their names");
        *outProblem = problem;
        return NULL;
    }
    for (i = 0; i < count; i++)
    {
        const String name = lump.readText(names + i * NAME_SIZE, NAME_SIZE);
        const long position = HEADER_SIZE + i * INSTRUMENT_SIZE;
        if (i < GeneralMidi::PROGRAMS)
        {
            programs.add(readInstrument(lump, position, name, FALSE));
        }
        else
        {
            percussions.add(readInstrument(lump, position, name, TRUE));
        }
    }
    return new FmInstrumentBank(programs, percussions, GeneralMidi::FIRST_PERCUSSION_KEY);
}
