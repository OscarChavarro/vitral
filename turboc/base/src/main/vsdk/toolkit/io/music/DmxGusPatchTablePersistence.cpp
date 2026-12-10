#include "java/lang/Integer.h"

#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/music/DmxGusPatchTablePersistence.h"
#include "vsdk/toolkit/media/music/DmxGusPatchTable.h"


/**
The fields of a line without its comment, separated by commas and without the spaces at their ends
*/
ArrayList<String> DmxGusPatchTablePersistence::splitLine(const String &line)
{
    ArrayList<String> fields;
    const long comment = line.indexOf('#');
    String text = line;

    if (comment >= 0)
    {
        text = line.substring(0, comment);
    }
    long start = 0;

    for (long comma = text.indexOf(','); comma >= 0; comma = text.indexOf(',', start))
    {
        fields.add(text.substring(start, comma).trim());
        start = comma + 1;
    }
    fields.add(text.substring(start).trim());
    return fields;
}

/**
C++ port note: the numbers are read with the Integer::parseInt that reports
an invalid text instead of throwing (its int has 16 bits on Turbo C++ 3.0,
enough for the numbers of the patches)
*/
DmxGusPatchTable *DmxGusPatchTablePersistence::importPatchTable(PersistenceElement &in, long length,
                                                                String *outProblem)
{
    String problem;
    const DoomLumpBytes lump(in, length, "DmxGusPatchTablePersistence", "vsdk.toolkit.media.music.DmxGusPatchTable",
                             "patches", &problem);
    ArrayList<DmxGusPatch> patches;
    String line;
    BOOLEAN ended = FALSE;
    long i;
    long k;

    if (lump.hasFailed())
    {
        *outProblem = problem;
        return NULL;
    }
    for (i = 0; i <= lump.size() && !ended; i++)
    {
        const char c = i < lump.size() ? ((char)(lump.readUnsignedByte(i))) : 0;

        ended = c == 0;
        if (!ended && c != '\n')
        {
            char characters[2];

            characters[0] = c;
            characters[1] = 0;
            line += characters;
            continue;
        }

        const ArrayList<String> fields = splitLine(line);
        line = String();
        if (((long)(fields.size())) < FIELDS)
        {
            continue;
        }

        long memory[DmxGusPatch::MEMORY_SIZES];
        int number = 0;
        BOOLEAN numbers = TRUE;
        for (k = 0; k < DmxGusPatch::MEMORY_SIZES && numbers; k++)
        {
            numbers = Integer::parseInt(fields.get(k + 1), &number);
            memory[k] = number;
        }
        if (!numbers || !Integer::parseInt(fields.get(0), &number))
        {
            lump.fail("a number of a patch is not a number");
            *outProblem = problem;
            return NULL;
        }
        patches.add(DmxGusPatch(number, memory, fields.get(FIELDS - 1)));
    }
    return new DmxGusPatchTable(patches);
}
