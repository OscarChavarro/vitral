package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

/**
The REJECT lump: one bit for each ordered pair of sectors, a matrix of N x N
bits for the N sectors of a map, whose row is the sector where a monster is
(from) and whose column the sector of its target (to). A set bit rejects the
reach: the engine does not even check the line of sight from one sector to
the other (P_CheckSight), so the monster does not see its target there; a
clear bit leaves the decision to that check. The bit of the pair (from, to)
is the bit number from * sectorCount + to, counted from the lowest bit of
the first byte.

The bytes are kept as read (unsigned, from 0 to 255). Some maps have a
shorter lump than their sectors need: `covers` tells whether a pair has its
bit in the lump, and the engine decides what the missing bits are.
*/
public class DoomSectorReachRejectionTable
{
    private final int sectorCount;
    private final ArrayList<Integer> bytes;

    public DoomSectorReachRejectionTable()
    {
        this(0, new ArrayList<Integer>());
    }

    public DoomSectorReachRejectionTable(int inSectorCount, ArrayList<Integer> inBytes)
    {
        sectorCount = inSectorCount;
        bytes = new ArrayList<Integer>(inBytes);
    }

    public int getSectorCount()
    {
        return sectorCount;
    }

    public ArrayList<Integer> getBytes()
    {
        return bytes;
    }

    /**
    The number of bytes that all the pairs of sectors need
    */
    public int getNeededBytes()
    {
        return (sectorCount * sectorCount + 7) / 8;
    }

    public boolean covers(int from, int to)
    {
        return (from * sectorCount + to) / 8 < bytes.size();
    }

    public boolean isRejected(int from, int to)
    {
        final int pair = from * sectorCount + to;
        return (bytes.get(pair / 8) & (1 << (pair % 8))) != 0;
    }
}
