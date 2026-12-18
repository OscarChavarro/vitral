#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/music/doom/DmxInstrumentBankPersistence.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"

constexpr int DmxInstrumentBankPersistence::HEADER_SIZE;
constexpr int DmxInstrumentBankPersistence::INSTRUMENT_SIZE;
constexpr int DmxInstrumentBankPersistence::NAME_SIZE;
constexpr int DmxInstrumentBankPersistence::PERCUSSIONS;
constexpr int DmxInstrumentBankPersistence::OCTAVE_OF_DMX;
constexpr int DmxInstrumentBankPersistence::CENTERED_TUNING;
constexpr double DmxInstrumentBankPersistence::TUNING_STEPS;
constexpr int DmxInstrumentBankPersistence::OPERATOR_SIZE;
constexpr int DmxInstrumentBankPersistence::VOICE_SIZE;
constexpr int DmxInstrumentBankPersistence::FIXED_NOTE;
constexpr int DmxInstrumentBankPersistence::DOUBLE_VOICE;
constexpr int DmxInstrumentBankPersistence::PERCUSSION_NOTE;
constexpr int DmxInstrumentBankPersistence::SCALING_BITS;

FmOperator DmxInstrumentBankPersistence::readOperator(const DoomLumpBytes &lump, int position, bool hasLevel)
{
    const int scaling = lump.readUnsignedByte(position + 4) & SCALING_BITS;
    const int level = hasLevel ? lump.readUnsignedByte(position + 5) & ~SCALING_BITS : 0;
    return OplRegisters::operatorOf(lump.readUnsignedByte(position), scaling | level,
                                    lump.readUnsignedByte(position + 1), lump.readUnsignedByte(position + 2),
                                    lump.readUnsignedByte(position + 3));
}

FmVoice DmxInstrumentBankPersistence::readVoice(const DoomLumpBytes &lump, int position, bool fixedNote)
{
    const FmOperator modulator = readOperator(lump, position, true);
    const FmOperator carrier = readOperator(lump, position + OPERATOR_SIZE + 1, false);
    const int noteOffset = fixedNote ? 0 : lump.readShort(position + VOICE_SIZE - 2);
    return OplRegisters::voiceOf(modulator, carrier, lump.readUnsignedByte(position + OPERATOR_SIZE),
                                 noteOffset + OCTAVE_OF_DMX);
}

FmInstrument DmxInstrumentBankPersistence::readInstrument(const DoomLumpBytes &lump, int position,
                                                          const java::String &name, bool percussion)
{
    const int flags = lump.readShort(position);
    const bool fixedNote = (flags & FIXED_NOTE) != 0;
    int fixedKey = percussion ? PERCUSSION_NOTE : FmInstrument::NO_FIXED_KEY;
    if (fixedNote)
    {
        fixedKey = lump.readUnsignedByte(position + 3);
    }
    return FmInstrument(name, fixedKey, readVoice(lump, position + 4, fixedNote),
                        readVoice(lump, position + 4 + VOICE_SIZE, fixedNote), (flags & DOUBLE_VOICE) != 0,
                        (lump.readUnsignedByte(position + 2) - CENTERED_TUNING) / TUNING_STEPS);
}

FmInstrumentBank *DmxInstrumentBankPersistence::importInstrumentBank(PersistenceElement &in, int length)
{
    const DoomLumpBytes lump(in, length, "DmxInstrumentBankPersistence",
                             "vsdk.toolkit.media.music.synthesis.FmInstrumentBank", "instruments");
    const int count = GeneralMidi::PROGRAMS + PERCUSSIONS;
    if (lump.size() < HEADER_SIZE || !lump.readText(0, HEADER_SIZE).equals("#OPL_II#"))
    {
        return nullptr;
    }
    const int names = HEADER_SIZE + count * INSTRUMENT_SIZE;
    if (lump.size() < names + count * NAME_SIZE)
    {
        lump.fail("shorter than the instruments and their names");
    }
    java::ArrayList<FmInstrument> programs;
    java::ArrayList<FmInstrument> percussions;
    for (int i = 0; i < count; i++)
    {
        const java::String name = lump.readText(names + i * NAME_SIZE, NAME_SIZE);
        const int position = HEADER_SIZE + i * INSTRUMENT_SIZE;
        if (i < GeneralMidi::PROGRAMS)
        {
            programs.add(readInstrument(lump, position, name, false));
        }
        else
        {
            percussions.add(readInstrument(lump, position, name, true));
        }
    }
    return new FmInstrumentBank(programs, percussions, GeneralMidi::FIRST_PERCUSSION_KEY);
}
