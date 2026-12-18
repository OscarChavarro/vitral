#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.h"

#include "java/util/Iterator.h"
#include "java/util/TreeSet.txx"

static long atLeastZero(long value)
{
    return value < 0 ? 0 : value;
}

long DoomLineBlockGrid::getBlockCount() const
{
    long blocks;
    long offsets;

    if (!hasHeader())
    {
        return 0;
    }
    blocks = atLeastZero(getColumns()) * atLeastZero(getRows());
    offsets = words.size() - HEADER_WORDS;
    return blocks < offsets ? blocks : offsets;
}

Bounds2Di DoomLineBlockGrid::getBlockBounds(long block) const
{
    const long x = getOrigin().x() + getColumnOf(block) * BLOCK_SIZE;
    const long y = getOrigin().y() + getRowOf(block) * BLOCK_SIZE;

    return Bounds2Di(Vector2Di(x, y), Vector2Di(x + BLOCK_SIZE, y + BLOCK_SIZE));
}

Bounds2Di DoomLineBlockGrid::getBounds() const
{
    const Vector2Di origin = getOrigin();

    return Bounds2Di(origin, Vector2Di(origin.x() + atLeastZero(getColumns()) * BLOCK_SIZE,
                                       origin.y() + atLeastZero(getRows()) * BLOCK_SIZE));
}

ArrayList<long> DoomLineBlockGrid::getListStarts() const
{
    ArrayList<long> starts;
    BOOLEAN starting = TRUE;
    long k;

    if (!hasHeader())
    {
        return starts;
    }
    for (k = HEADER_WORDS + getBlockCount(); k < words.size(); k++)
    {
        if (starting)
        {
            starts.add(k);
        }
        starting = words.get(k) == LIST_END;
    }
    return starts;
}

ArrayList<long> DoomLineBlockGrid::getListWords(long offset) const
{
    ArrayList<long> lines;
    long k;

    if (offset < 0)
    {
        return lines;
    }
    for (k = offset; k < words.size() && words.get(k) != LIST_END; k++)
    {
        lines.add(((long)words.get(k)) & 0xFFFFL);
    }
    return lines;
}

ArrayList<long> DoomLineBlockGrid::getLines(long block) const
{
    const ArrayList<long> listWords = getListWords(getListOffsetOf(block));
    ArrayList<long> lines;
    long first = 0;
    long i;

    if (!listWords.isEmpty() && listWords.get(0) == LIST_START)
    {
        first = 1;
    }
    for (i = first; i < listWords.size(); i++)
    {
        lines.add(listWords.get(i));
    }
    return lines;
}

ArrayList<long> DoomLineBlockGrid::getBlocksOfList(long list) const
{
    ArrayList<long> blocks;
    const ArrayList<long> starts = getListStarts();
    long block;

    if (list < 0 || list >= starts.size())
    {
        return blocks;
    }
    const long first = starts.get(list);
    long last = words.size() - 1;
    if (list + 1 < starts.size())
    {
        last = starts.get(list + 1) - 1;
    }
    for (block = 0; block < getBlockCount(); block++)
    {
        const long offset = getListOffsetOf(block);
        if (offset >= first && offset <= last)
        {
            blocks.add(block);
        }
    }
    return blocks;
}

long DoomLineBlockGrid::getListIndexOf(long offset) const
{
    const ArrayList<long> starts = getListStarts();
    long list = -1;
    long i;

    if (offset >= words.size())
    {
        return -1;
    }
    for (i = 0; i < starts.size() && starts.get(i) <= offset; i++)
    {
        list = i;
    }
    return list;
}

ArrayList<long> DoomLineBlockGrid::getLinesOf(const ArrayList<long> &blocks) const
{
    TreeSet<long> lines;
    ArrayList<long> sorted;
    long i;
    long k;

    for (i = 0; i < blocks.size(); i++)
    {
        const ArrayList<long> blockLines = getLines(blocks.get(i));
        for (k = 0; k < blockLines.size(); k++)
        {
            lines.add(blockLines.get(k));
        }
    }
    Iterator<long> line = lines.iterator();
    while (line.hasNext())
    {
        sorted.add(line.next());
    }
    return sorted;
}
