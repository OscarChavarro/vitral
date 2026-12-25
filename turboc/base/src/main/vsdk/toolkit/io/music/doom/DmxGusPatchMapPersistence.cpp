#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Integer.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/music/doom/DmxGusPatchMapPersistence.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"

ArrayList<String> DmxGusPatchMapPersistence::splitLine(const String &line)
{
    ArrayList<String> fields;
    const int comment = line.indexOf('#');
    String text = line;
    int start = 0;
    int comma;

    if (comment >= 0)
    {
        text = line.substring(0, comment);
    }
    for (comma = text.indexOf(','); comma >= 0; comma = text.indexOf(',', start))
    {
        fields.add(text.substring(start, comma).trim());
        start = comma + 1;
    }
    fields.add(text.substring(start).trim());
    return fields;
}

SampledInstrumentMap *DmxGusPatchMapPersistence::importPatchMap(PersistenceElement &in, long length, int memory,
                                                                String *outProblemRef)
{
    String problem;
    const DoomLumpBytes lump(in, length, "DmxGusPatchMapPersistence",
                             "vsdk.toolkit.media.music.synthesis.SampledInstrumentMap", "patches", &problem);
    SampledInstrumentMap map;
    ArrayList<String> fileOfPatch;
    String line;
    BOOLEAN ended = FALSE;
    long i;

    for (i = 0; i < INSTRUMENTS; i++)
    {
        fileOfPatch.add(String());
    }
    for (i = 0; i <= lump.size() && !ended && !lump.hasFailed(); i++)
    {
        char characters[2];

        characters[0] = 0;
        characters[1] = 0;
        if (i < lump.size())
        {
            characters[0] = (char)lump.readUnsignedByte(i);
        }
        ended = characters[0] == 0;
        if (!ended && characters[0] != '\n')
        {
            line += characters;
            continue;
        }
        const ArrayList<String> fields = splitLine(line);
        line = String();
        if (fields.size() >= FIELDS && !addPatch(map, fileOfPatch, fields, memory))
        {
            lump.fail("a number of a patch is not a number");
        }
    }
    if (lump.hasFailed())
    {
        *outProblemRef = problem;
        return NULL;
    }
    return new SampledInstrumentMap(map);
}

BOOLEAN DmxGusPatchMapPersistence::addPatch(SampledInstrumentMap &map, ArrayList<String> &fileOfPatch,
                                            const ArrayList<String> &fields, int memory)
{
    int numbers[1 + MEMORY_SIZES];
    int i;

    for (i = 0; i < 1 + MEMORY_SIZES; i++)
    {
        if (!Integer::parseInt(fields.get(i), &numbers[i]))
        {
            return FALSE;
        }
    }
    const int instrument = numbers[0];
    const int patch = numbers[Math::max(1, Math::min((int)MEMORY_SIZES, memory / MEMORY_STEP))];
    if (!isInstrument(instrument) || patch < 0 || patch >= INSTRUMENTS)
    {
        return TRUE;
    }
    if (fileOfPatch.get(patch).length() == 0)
    {
        fileOfPatch.set(patch, fields.get(FIELDS - 1));
    }
    String file = fileOfPatch.get(patch);
    if (memory == UNLIMITED_MEMORY)
    {
        file = fields.get(FIELDS - 1);
    }
    if (instrument < FIRST_PERCUSSION)
    {
        map.setProgramFile(instrument, file);
    }
    else
    {
        map.setPercussionFile(instrument - FIRST_PERCUSSION, file);
    }
    return TRUE;
}

BOOLEAN DmxGusPatchMapPersistence::isInstrument(int instrument)
{
    const int key = instrument - FIRST_PERCUSSION;

    return (instrument >= 0 && instrument < FIRST_PERCUSSION) ||
           (key >= FIRST_PATCHED_KEY && key <= LAST_PATCHED_KEY);
}
