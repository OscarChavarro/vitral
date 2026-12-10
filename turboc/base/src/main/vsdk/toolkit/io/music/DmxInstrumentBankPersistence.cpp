#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/music/DmxInstrumentBankPersistence.h"
#include "vsdk/toolkit/media/music/DmxInstrumentBank.h"


/**
The registers of an operator, a byte each: tremolo, attack, sustain, waveform, scale and level
*/
DmxOplOperator DmxInstrumentBankPersistence::readOperator(const DoomLumpBytes &lump, long position)
{
    return DmxOplOperator(lump.readUnsignedByte(position), lump.readUnsignedByte(position + 1),
                          lump.readUnsignedByte(position + 2), lump.readUnsignedByte(position + 3),
                          lump.readUnsignedByte(position + 4), lump.readUnsignedByte(position + 5));
}

/**
The modulator, the feedback, the carrier, a byte not used and the offset of the notes (16 bits, signed)
*/
DmxOplVoice DmxInstrumentBankPersistence::readVoice(const DoomLumpBytes &lump, long position)
{
    return DmxOplVoice(readOperator(lump, position), lump.readUnsignedByte(position + OPERATOR_SIZE),
                       readOperator(lump, position + OPERATOR_SIZE + 1), lump.readShort(position + VOICE_SIZE - 2));
}

/**
Each instrument has its flags (16 bits), the fine tuning, the fixed note, and its two voices
*/
DmxInstrumentBank *DmxInstrumentBankPersistence::importInstrumentBank(PersistenceElement &in, long length,
                                                                      String *outProblem)
{
    String problem;
    const DoomLumpBytes lump(in, length, "DmxInstrumentBankPersistence",
                             "vsdk.toolkit.media.music.DmxInstrumentBank", "instruments", &problem);
    const long count = DmxInstrumentBank::PROGRAMS + DmxInstrumentBank::PERCUSSIONS;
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

    const long names = HEADER_SIZE + count * INSTRUMENT_SIZE;
    if (lump.size() < names + count * NAME_SIZE)
    {
        lump.fail("shorter than the instruments and their names");
        *outProblem = problem;
        return NULL;
    }

    ArrayList<DmxInstrument> instruments;
    for (i = 0; i < count; i++)
    {
        const long position = HEADER_SIZE + i * INSTRUMENT_SIZE;
        instruments.add(DmxInstrument(lump.readShort(position) & 0xFFFF, lump.readUnsignedByte(position + 2),
                                      lump.readUnsignedByte(position + 3), readVoice(lump, position + 4),
                                      readVoice(lump, position + 4 + VOICE_SIZE),
                                      lump.readText(names + i * NAME_SIZE, NAME_SIZE)));
    }
    return new DmxInstrumentBank(instruments);
}
