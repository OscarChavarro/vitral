#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/scene/doom/DoomBspLineSegmentElevation.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/Comparator.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"

const double DoomBspLineSegmentElevation::SAME_PLACE = 0.5;

DoomBspLineSegmentElevation::DoomBspLineSegmentElevation(const DoomMap &map, const DoomMapMedia &media,
                                                         long inLineSegment)
    : lineSegment(inLineSegment), offset(map.getLineSegments().get(inLineSegment).getOffset()),
      side(map, media, map.getLineSegments().get(inLineSegment).getLine(),
           map.getLineSegments().get(inLineSegment).getSide()),
      spanStart(0.0), spanEnd(0.0), cuts()
{
    long i;
    const DoomBspLineSegment &seg = map.getLineSegments().get(inLineSegment);

    spanStart = positionOf(map, seg.getLine(), seg.getSide(), seg.getStartVertex());
    spanEnd = positionOf(map, seg.getLine(), seg.getSide(), seg.getEndVertex());
    for ( i = 0; i < map.getLineSegments().size(); i++ ) {
        const DoomBspLineSegment &other = map.getLineSegments().get(i);
        if ( other.getLine() == seg.getLine() && other.getSide() == seg.getSide() ) {
            addCut(positionOf(map, seg.getLine(), seg.getSide(), other.getStartVertex()));
            addCut(positionOf(map, seg.getLine(), seg.getSide(), other.getEndVertex()));
        }
    }
    cuts.sort(_NaturalOrderComparator<double>());
}

double DoomBspLineSegmentElevation::positionOf(const DoomMap &map, long line, long sideOfLine, long vertex)
{
    const DoomLine &l = map.getLines().get(line);
    const Vector2Di &start = map.getVertices().get(sideOfLine == 0 ? l.getStartVertex() : l.getEndVertex());
    const Vector2Di &end = map.getVertices().get(sideOfLine == 0 ? l.getEndVertex() : l.getStartVertex());
    const Vector2Di &point = map.getVertices().get(vertex);
    const double alongX = (double)(end.x() - start.x());
    const double alongY = (double)(end.y() - start.y());
    const double length = Math::sqrt(alongX * alongX + alongY * alongY);

    if ( length <= 0.0 ) {
        return 0.0;
    }
    const double position = (((double)(point.x() - start.x())) * alongX +
                             ((double)(point.y() - start.y())) * alongY) / length;
    return position < 0.0 ? 0.0 : (position > length ? length : position);
}

void DoomBspLineSegmentElevation::addCut(double position)
{
    long i;

    if ( position < SAME_PLACE || position > side.getLength() - SAME_PLACE ) {
        return;
    }
    for ( i = 0; i < cuts.size(); i++ ) {
        if ( Math::abs(cuts.get(i) - position) < SAME_PLACE ) {
            return;
        }
    }
    cuts.add(position);
}

long DoomBspLineSegmentElevation::getLineSegment() const
{
    return lineSegment;
}

long DoomBspLineSegmentElevation::getOffset() const
{
    return offset;
}

const DoomLineSideElevation &DoomBspLineSegmentElevation::getSide() const
{
    return side;
}

double DoomBspLineSegmentElevation::getSpanStart() const
{
    return spanStart;
}

double DoomBspLineSegmentElevation::getSpanEnd() const
{
    return spanEnd;
}

double DoomBspLineSegmentElevation::getSpanLength() const
{
    return spanEnd - spanStart;
}

const ArrayList<double> &DoomBspLineSegmentElevation::getCuts() const
{
    return cuts;
}
