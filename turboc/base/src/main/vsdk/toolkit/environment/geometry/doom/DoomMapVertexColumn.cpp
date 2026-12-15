#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"

DoomMapVertexColumn::DoomMapVertexColumn()
    : index(0), position(), heights()
{
    heights.add(0);
}

DoomMapVertexColumn::DoomMapVertexColumn(long inIndex, const Vector2Di &inPosition,
                                         const ArrayList<long> &inHeights)
    : index(inIndex), position(inPosition), heights()
{
    long i;

    for ( i = 0; i < inHeights.size(); i++ ) {
        const long height = inHeights.get(i);
        long place = 0;

        while ( place < heights.size() && heights.get(place) < height ) {
            place++;
        }
        if ( place == heights.size() || heights.get(place) != height ) {
            heights.add(place, height);
        }
    }
}

ArrayList<DoomMapVertexColumn> DoomMapVertexColumn::columnsOf(const DoomMap &map)
{
    long i;
    const long count = (long)map.getVertices().size();
    ArrayList<ArrayList<long> > heights;
    for ( i = 0; i < count; i++ ) {
        heights.add(ArrayList<long>());
    }
    for ( i = 0; i < map.getLineSegments().size(); i++ ) {
        const DoomBspLineSegment &segment = map.getLineSegments().get(i);
        const long front = map.getLineSegmentFrontSector(i);
        const long back = map.getLineSegmentBackSector(i);
        addHeights(map, front, heights.get(segment.getStartVertex()));
        addHeights(map, back, heights.get(segment.getStartVertex()));
        addHeights(map, front, heights.get(segment.getEndVertex()));
        addHeights(map, back, heights.get(segment.getEndVertex()));
    }
    ArrayList<DoomMapVertexColumn> columns;
    for ( i = 0; i < count; i++ ) {
        const Vector2Di &position = map.getVertices().get(i);
        if ( heights.get(i).isEmpty() && map.getLeaves().size() > 0 ) {
            addHeights(map, map.getLeafSector(map.leafAt(position)), heights.get(i));
        }
        if ( heights.get(i).isEmpty() ) {
            heights.get(i).add(0);
        }
        columns.add(DoomMapVertexColumn(i, position, heights.get(i)));
    }
    return columns;
}

void DoomMapVertexColumn::addHeights(const DoomMap &map, long sector, ArrayList<long> &heights)
{
    if ( sector == DoomMap::NO_SECTOR ) {
        return;
    }
    heights.add(map.getSectors().get(sector).getFloorHeight());
    heights.add(map.getSectors().get(sector).getCeilingHeight());
}

long DoomMapVertexColumn::getIndex() const
{
    return index;
}

const Vector2Di &DoomMapVertexColumn::getPosition() const
{
    return position;
}

long DoomMapVertexColumn::getHeightCount() const
{
    return (long)heights.size();
}

long DoomMapVertexColumn::getHeight(long i) const
{
    return heights.get(i);
}

long DoomMapVertexColumn::getLowest() const
{
    return heights.get(0);
}

long DoomMapVertexColumn::getHighest() const
{
    return heights.get(heights.size() - 1);
}
