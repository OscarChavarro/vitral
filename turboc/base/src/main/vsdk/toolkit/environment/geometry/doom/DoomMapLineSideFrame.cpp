#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapLineSideFrame.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

DoomMapLineSideFrame::DoomMapLineSideFrame()
    : lineSide(0), sector(0), frame()
{
}

DoomMapLineSideFrame::DoomMapLineSideFrame(long inLineSide, long inSector, const DoomMapLineFrame &inFrame)
    : lineSide(inLineSide), sector(inSector), frame(inFrame)
{
}

ArrayList<DoomMapLineSideFrame> DoomMapLineSideFrame::framesOf(const DoomMap &map)
{
    long i;
    long side;
    ArrayList<DoomMapLineSideFrame> frames;

    for ( i = 0; i < map.getLines().size(); i++ ) {
        const DoomLine &line = map.getLines().get(i);
        for ( side = 0; side < 2; side++ ) {
            if ( !line.hasSide(side) ) {
                continue;
            }
            const long sector = map.getLineSector(i, side);
            const long start = side == 0 ? line.getStartVertex() : line.getEndVertex();
            const long end = side == 0 ? line.getEndVertex() : line.getStartVertex();
            ArrayList<long> heights;
            heights.add(map.getSectors().get(sector).getFloorHeight());
            heights.add(map.getSectors().get(sector).getCeilingHeight());
            frames.add(DoomMapLineSideFrame(line.getSide(side), sector, DoomMapLineFrame(i,
                DoomMapVertexColumn(start, map.getVertices().get(start), heights),
                DoomMapVertexColumn(end, map.getVertices().get(end), heights))));
        }
    }
    return frames;
}

DoomMapLineSideFrame DoomMapLineSideFrame::ofLineSegment(const DoomMap &map, long lineSegment)
{
    const DoomBspLineSegment &seg = map.getLineSegments().get(lineSegment);
    const long sector = map.getLineSegmentFrontSector(lineSegment);
    ArrayList<long> heights;
    heights.add(map.getSectors().get(sector).getFloorHeight());
    heights.add(map.getSectors().get(sector).getCeilingHeight());
    return DoomMapLineSideFrame(map.getLines().get(seg.getLine()).getSide(seg.getSide()), sector,
        DoomMapLineFrame(seg.getLine(),
            DoomMapVertexColumn(seg.getStartVertex(), map.getVertices().get(seg.getStartVertex()), heights),
            DoomMapVertexColumn(seg.getEndVertex(), map.getVertices().get(seg.getEndVertex()), heights)));
}

ArrayList<DoomMapLineSideFrame> DoomMapLineSideFrame::framesOfLineSegments(const DoomMap &map)
{
    long i;
    ArrayList<DoomMapLineSideFrame> frames;

    for ( i = 0; i < map.getLineSegments().size(); i++ ) {
        frames.add(ofLineSegment(map, i));
    }
    return frames;
}

long DoomMapLineSideFrame::getLineSide() const
{
    return lineSide;
}

long DoomMapLineSideFrame::getSector() const
{
    return sector;
}

const DoomMapLineFrame &DoomMapLineSideFrame::getFrame() const
{
    return frame;
}
