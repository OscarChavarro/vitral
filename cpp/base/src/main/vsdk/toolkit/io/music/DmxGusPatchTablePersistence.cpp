#include "java/lang/Integer.h"
#include "java/lang/NumberFormatException.h"

#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/music/DmxGusPatchTablePersistence.h"
#include "vsdk/toolkit/media/music/DmxGusPatchTable.h"

constexpr int DmxGusPatchTablePersistence::FIELDS;

/**
The fields of a line without its comment, separated by commas and without the spaces at their ends
*/
java::ArrayList<java::String> DmxGusPatchTablePersistence::splitLine(const java::String &line)
{
    java::ArrayList<java::String> fields;
    const int comment = line.indexOf('#');
    const java::String text = comment < 0 ? line : line.substring(0, comment);
    int start = 0;

    for (int comma = text.indexOf(','); comma >= 0; comma = text.indexOf(',', start))
    {
        fields.add(text.substring(start, comma).trim());
        start = comma + 1;
    }
    fields.add(text.substring(start).trim());
    return fields;
}

DmxGusPatchTable *DmxGusPatchTablePersistence::importPatchTable(PersistenceElement &in, int length)
{
    const DoomLumpBytes lump(in, length, "DmxGusPatchTablePersistence", "vsdk.toolkit.media.music.DmxGusPatchTable",
                             "patches");
    java::ArrayList<DmxGusPatch> patches;
    java::String line;

    bool ended = false;
    for (int i = 0; i <= lump.size() && !ended; i++)
    {
        const char c = i < lump.size() ? static_cast<char>(lump.readUnsignedByte(i)) : 0;
        ended = c == 0;
        if (!ended && c != '\n')
        {
            line += c;
            continue;
        }
        const java::ArrayList<java::String> fields = splitLine(line);
        line = java::String();
        if (static_cast<int>(fields.size()) < FIELDS)
        {
            continue;
        }
        try
        {
            int memory[DmxGusPatch::MEMORY_SIZES];
            for (int k = 0; k < DmxGusPatch::MEMORY_SIZES; k++)
            {
                memory[k] = java::Integer::parseInt(fields.get(k + 1));
            }
            patches.add(DmxGusPatch(java::Integer::parseInt(fields.get(0)), memory, fields.get(FIELDS - 1)));
        }
        catch (const java::NumberFormatException &)
        {
            lump.fail("a number of a patch is not a number");
        }
    }
    return new DmxGusPatchTable(patches);
}
