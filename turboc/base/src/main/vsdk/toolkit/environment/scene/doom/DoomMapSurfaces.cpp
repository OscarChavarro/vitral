#include <math.h>

#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineSpecial.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafPolygons.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"


BOOLEAN DoomMapSurfaces::isSky(const DoomMap &map, const String &flat)
{
    return flat.equalsIgnoreCase(map.getSkyBackground().getFlat());
}

BOOLEAN DoomMapSurfaces::hasTexture(const String &name)
{
    return !name.isEmpty() && !name.equals("-");
}

double DoomMapSurfaces::minimum(double a, double b)
{
    return a < b ? a : b;
}

double DoomMapSurfaces::maximum(double a, double b)
{
    return a > b ? a : b;
}

double DoomMapSurfaces::unitsOf(fixed_t height)
{
    return height / ((double)(FixedPointDefs::FRACUNIT));
}

ArrayList<long> DoomMapSurfaces::indexes(long count)
{
    ArrayList<long> all;
    for (long i = 0; i < count; i++)
    {
        all.add(i);
    }
    return all;
}

DoomMapSurfaces::ColumnRuns::ColumnRuns(const String &inName, const DoomPicture &picture)
    : name(inName), columns()
{
    for (long x = 0; x < picture.getWidth(); x++)
    {
        ArrayList<long> runs;
        long y = 0;
        while (y < picture.getHeight())
        {
            if (!picture.isOpaque(x, y))
            {
                y++;
                continue;
            }
            const long first = y;
            while (y < picture.getHeight() && picture.isOpaque(x, y))
            {
                y++;
            }
            runs.add(first);
            runs.add(y);
        }
        columns.add(runs);
    }
}

BOOLEAN DoomMapSurfaces::ColumnRuns::sameRuns(long a, long b) const
{
    const ArrayList<long> &first = columns.get(a);
    const ArrayList<long> &second = columns.get(b);
    if (first.size() != second.size())
    {
        return FALSE;
    }
    for (long i = 0; i < first.size(); i++)
    {
        if (first.get(i) != second.get(i))
        {
            return FALSE;
        }
    }
    return TRUE;
}

DoomMapSurfaces::SegFrame::SegFrame(const Vector2Dd &inStart, const Vector2Dd &inEnd, double inFirstColumn,
                                    long inLightLevel, BOOLEAN inScrolling)
    : start(inStart), end(inEnd), firstColumn(inFirstColumn),
      length(sqrt((inEnd.x() - inStart.x()) * (inEnd.x() - inStart.x()) + (inEnd.y() - inStart.y()) * (inEnd.y() - inStart.y()))),
      lightLevel(inLightLevel), scrolling(inScrolling)
{
}

DoomSurface DoomMapSurfaces::SegFrame::quad(const String &image, double from, double to, double bottom,
                                            double top, double middle, long sidePart) const
{
    const double a = length > 0.0 ? (from - firstColumn) / length : 0.0;
    const double b = length > 0.0 ? (to - firstColumn) / length : 0.0;
    const Vector2Dd p(start.x() + a * (end.x() - start.x()), start.y() + a * (end.y() - start.y()));
    const Vector2Dd q(start.x() + b * (end.x() - start.x()), start.y() + b * (end.y() - start.y()));
    ArrayList<Vector3Dd> vertices;
    vertices.add(Vector3Dd(p.x(), p.y(), bottom));
    vertices.add(Vector3Dd(q.x(), q.y(), bottom));
    vertices.add(Vector3Dd(q.x(), q.y(), top));
    vertices.add(Vector3Dd(p.x(), p.y(), top));
    ArrayList<Vector2Dd> texels;
    texels.add(Vector2Dd(from, middle - bottom));
    texels.add(Vector2Dd(to, middle - bottom));
    texels.add(Vector2Dd(to, middle - top));
    texels.add(Vector2Dd(from, middle - top));
    return DoomSurface(DoomSurface::WALL, image, lightLevel, vertices, texels, scrolling, sidePart);
}

DoomMapSurfaces::DoomMapSurfaces(const DoomMap &map, const DoomMapMedia &media)
    : surfaces()
{
    const DoomMapDynamicState state(map);
    const DoomBspLeafPolygons polygons(map);
    build(map, media, state, polygons, indexes(((long)(map.getLeaves().size()))),
          indexes(((long)(map.getLineSegments().size()))));
}

DoomMapSurfaces::DoomMapSurfaces(const DoomMap &map, const DoomMapMedia &media, const DoomMapDynamicState &state,
                                 const DoomBspLeafPolygons &polygons, const ArrayList<long> &subSectors,
                                 const ArrayList<long> &segs)
    : surfaces()
{
    build(map, media, state, polygons, subSectors, segs);
}

DoomMapSurfaces::DoomMapSurfaces()
    : surfaces()
{
}

DoomMapSurfaces DoomMapSurfaces::ofLineSide(const DoomMap &map, const DoomMapMedia &media, long line, long side)
{
    DoomMapSurfaces wall;
    const DoomMapDynamicState state(map);
    ArrayList<ColumnRuns> runs;
    const DoomLine &l = map.getLines().get(line);
    const Vector2Di &start = map.getVertices().get(side == 0 ? l.getStartVertex() : l.getEndVertex());
    const Vector2Di &end = map.getVertices().get(side == 0 ? l.getEndVertex() : l.getStartVertex());
    wall.addWall(map, media, state, line, side, start, end, 0, runs);
    return wall;
}

DoomMapSurfaces DoomMapSurfaces::ofLineSegment(const DoomMap &map, const DoomMapMedia &media, long segIndex)
{
    DoomMapSurfaces wall;
    const DoomMapDynamicState state(map);
    ArrayList<ColumnRuns> runs;
    wall.addSeg(map, media, state, segIndex, runs);
    return wall;
}

DoomMapSurfaces DoomMapSurfaces::ofSector(const DoomMap &map, const DoomMapMedia &media, long sector)
{
    return ofSectorSet(map, media, listOf(sector), TRUE);
}

DoomMapSurfaces DoomMapSurfaces::withoutSector(const DoomMap &map, const DoomMapMedia &media, long sector)
{
    return ofSectorSet(map, media, listOf(sector), FALSE);
}

DoomMapSurfaces DoomMapSurfaces::ofSectors(const DoomMap &map, const DoomMapMedia &media,
                                           const ArrayList<long> &sectors)
{
    return ofSectorSet(map, media, sectors, TRUE);
}

DoomMapSurfaces DoomMapSurfaces::withoutSectors(const DoomMap &map, const DoomMapMedia &media,
                                                const ArrayList<long> &sectors)
{
    return ofSectorSet(map, media, sectors, FALSE);
}

DoomMapSurfaces DoomMapSurfaces::ofSectorSet(const DoomMap &map, const DoomMapMedia &media,
                                             const ArrayList<long> &sectors, BOOLEAN inside)
{
    long i;
    const long count = map.getSectors().size();
    ArrayList<BOOLEAN> marked;
    for (i = 0; i < count; i++)
    {
        marked.add(FALSE);
    }
    for (i = 0; i < sectors.size(); i++)
    {
        const long sector = sectors.get(i);
        if (sector >= 0 && sector < count)
        {
            marked.set(sector, TRUE);
        }
    }
    ArrayList<long> subSectors;
    for (i = 0; i < ((long)(map.getLeaves().size())); i++)
    {
        if (isMarked(marked, map.getLeafSector(i)) == inside)
        {
            subSectors.add(i);
        }
    }
    ArrayList<long> segs;
    for (i = 0; i < ((long)(map.getLineSegments().size())); i++)
    {
        if (isMarked(marked, map.getLineSegmentFrontSector(i)) == inside)
        {
            segs.add(i);
        }
    }
    const DoomMapDynamicState state(map);
    const DoomBspLeafPolygons polygons(map);
    return DoomMapSurfaces(map, media, state, polygons, subSectors, segs);
}

BOOLEAN DoomMapSurfaces::isMarked(const ArrayList<BOOLEAN> &marked, long sector)
{
    return sector >= 0 && sector < marked.size() && marked.get(sector);
}

ArrayList<long> DoomMapSurfaces::listOf(long sector)
{
    ArrayList<long> sectors;
    sectors.add(sector);
    return sectors;
}

DoomMapSurfaces DoomMapSurfaces::ofLeaves(const DoomMap &map, const DoomMapMedia &media,
                                          const ArrayList<long> &leaves)
{
    return ofLeafSet(map, media, leaves, TRUE);
}

DoomMapSurfaces DoomMapSurfaces::withoutLeaves(const DoomMap &map, const DoomMapMedia &media,
                                               const ArrayList<long> &leaves)
{
    return ofLeafSet(map, media, leaves, FALSE);
}

DoomMapSurfaces DoomMapSurfaces::ofLeafSet(const DoomMap &map, const DoomMapMedia &media,
                                           const ArrayList<long> &leaves, BOOLEAN inside)
{
    long i;
    long k;
    const long count = map.getLeaves().size();
    ArrayList<BOOLEAN> marked;
    for (i = 0; i < count; i++)
    {
        marked.add(FALSE);
    }
    for (i = 0; i < leaves.size(); i++)
    {
        const long leaf = leaves.get(i);
        if (leaf >= 0 && leaf < count)
        {
            marked.set(leaf, TRUE);
        }
    }
    ArrayList<long> subSectors;
    ArrayList<long> segs;
    for (i = 0; i < count; i++)
    {
        if (marked.get(i) != inside)
        {
            continue;
        }
        subSectors.add(i);
        const DoomBspLeaf &leaf = map.getLeaves().get(i);
        for (k = 0; k < leaf.getLineSegmentCount(); k++)
        {
            segs.add(leaf.getFirstLineSegment() + k);
        }
    }
    const DoomMapDynamicState state(map);
    const DoomBspLeafPolygons polygons(map);
    return DoomMapSurfaces(map, media, state, polygons, subSectors, segs);
}

void DoomMapSurfaces::build(const DoomMap &map, const DoomMapMedia &media, const DoomMapDynamicState &state,
                            const DoomBspLeafPolygons &polygons, const ArrayList<long> &subSectors,
                            const ArrayList<long> &segs)
{
    long i;
    for (i = 0; i < subSectors.size(); i++)
    {
        addFlats(map, state, polygons, subSectors.get(i));
    }
    ArrayList<ColumnRuns> runs;
    for (i = 0; i < segs.size(); i++)
    {
        addSeg(map, media, state, segs.get(i), runs);
    }
}

void DoomMapSurfaces::addFlats(const DoomMap &map, const DoomMapDynamicState &state,
                               const DoomBspLeafPolygons &polygons, long subSector)
{
    const ArrayList<Vector2Dd> &polygon = polygons.getPolygon(subSector);
    const long sectorIndex = map.getLeafSector(subSector);
    if (polygon.size() < 3 || sectorIndex == DoomMap::NO_SECTOR)
    {
        return;
    }
    const DoomSector &sector = map.getSectors().get(sectorIndex);
    const long light = sector.getLightLevel() & (LIGHT_LEVELS - 1);
    const double floorHeight = unitsOf(state.getFloorZ(sectorIndex));
    const double ceilingHeight = unitsOf(state.getCeilingZ(sectorIndex));
    const String &floorFlat = state.getFloorFlat(sectorIndex);
    ArrayList<Vector3Dd> floor;
    ArrayList<Vector2Dd> floorTexels;
    ArrayList<Vector3Dd> ceiling;
    ArrayList<Vector2Dd> ceilingTexels;
    for (long j = 0; j < polygon.size(); j++)
    {
        const Vector2Dd &point = polygon.get(j);
        floor.add(Vector3Dd(point.x(), point.y(), floorHeight));
        floorTexels.add(Vector2Dd(point.x(), -point.y()));
        // Clockwise seen from above, so that it faces down
        const Vector2Dd &reversed = polygon.get(((long)(polygon.size())) - 1 - j);
        ceiling.add(Vector3Dd(reversed.x(), reversed.y(), ceilingHeight));
        ceilingTexels.add(Vector2Dd(reversed.x(), -reversed.y()));
    }
    if (!isSky(map, floorFlat))
    {
        surfaces.add(DoomSurface(DoomSurface::FLOOR, floorFlat, light, floor, floorTexels));
    }
    if (!isSky(map, sector.getCeilingFlat()))
    {
        surfaces.add(DoomSurface(DoomSurface::CEILING, sector.getCeilingFlat(), light, ceiling, ceilingTexels));
    }
}

void DoomMapSurfaces::addSeg(const DoomMap &map, const DoomMapMedia &media, const DoomMapDynamicState &state,
                             long segIndex, ArrayList<ColumnRuns> &runs)
{
    const DoomBspLineSegment &seg = map.getLineSegments().get(segIndex);
    addWall(map, media, state, seg.getLine(), seg.getSide(), map.getVertices().get(seg.getStartVertex()),
            map.getVertices().get(seg.getEndVertex()), seg.getOffset(), runs);
}

void DoomMapSurfaces::addWall(const DoomMap &map, const DoomMapMedia &media, const DoomMapDynamicState &state,
                              long lineIndex, long sideOfLine, const Vector2Di &start, const Vector2Di &end,
                              long offset, ArrayList<ColumnRuns> &runs)
{
    const long frontIndex = map.getLineSector(lineIndex, sideOfLine);
    if (frontIndex == DoomMap::NO_SECTOR)
    {
        return;
    }
    const DoomLine &line = map.getLines().get(lineIndex);
    const long sideIndex = line.getSide(sideOfLine);
    const DoomLineSide &side = map.getLineSides().get(sideIndex);
    const String &upperTexture = state.getTexture(sideIndex, DoomMapDynamicState::UPPER);
    const String &middleTexture = state.getTexture(sideIndex, DoomMapDynamicState::MIDDLE);
    const String &lowerTexture = state.getTexture(sideIndex, DoomMapDynamicState::LOWER);
    const DoomSector &front = map.getSectors().get(frontIndex);
    long light = front.getLightLevel() & (LIGHT_LEVELS - 1);
    if (start.x() == end.x())
    {
        light += WALL_CONTRAST;
    }
    else if (start.y() == end.y())
    {
        light -= WALL_CONTRAST;
    }
    light = light < 0 ? 0 : (light >= LIGHT_LEVELS ? LIGHT_LEVELS - 1 : light);
    const BOOLEAN scrolls =
        sideOfLine == 0 &&
        DoomLineSpecial(DoomLineSpecial::SCROLL_FRONT_SIDE).isSpecial(state.getLineSpecial(lineIndex));
    const SegFrame frame(Vector2Dd(start.x(), start.y()), Vector2Dd(end.x(), end.y()),
                         side.getTextureOffset().x() + offset, light, scrolls);
    const double rowOffset = side.getTextureOffset().y();
    const double frontFloor = unitsOf(state.getFloorZ(frontIndex));
    const double frontTop = unitsOf(state.getCeilingZ(frontIndex));
    double frontCeiling = frontTop;
    const long backIndex = map.getLineSector(lineIndex, sideOfLine ^ 1);
    if (backIndex == DoomMap::NO_SECTOR)
    {
        const long height = media.getTexture(middleTexture).getHeight();
        const double middle =
            line.hasFlag(DoomLineFlag::LOWER_TEXTURE_UNPEGGED) ? frontFloor + height : frontCeiling;
        addPart(frame, middleTexture, frontFloor, frontCeiling, middle + rowOffset, DoomMapDynamicState::MIDDLE);
        return;
    }
    const DoomSector &back = map.getSectors().get(backIndex);
    const double backFloor = unitsOf(state.getFloorZ(backIndex));
    const double backCeiling = unitsOf(state.getCeilingZ(backIndex));
    // Between two skies, the wall above the lower ceiling is not drawn
    if (isSky(map, front.getCeilingFlat()) && isSky(map, back.getCeilingFlat()))
    {
        frontCeiling = backCeiling;
    }
    if (backCeiling < frontCeiling)
    {
        const long height = media.getTexture(upperTexture).getHeight();
        const double middle =
            line.hasFlag(DoomLineFlag::UPPER_TEXTURE_UNPEGGED) ? frontCeiling : backCeiling + height;
        addPart(frame, upperTexture, backCeiling, frontCeiling, middle + rowOffset, DoomMapDynamicState::UPPER);
    }
    if (backFloor > frontFloor)
    {
        const double middle = line.hasFlag(DoomLineFlag::LOWER_TEXTURE_UNPEGGED) ? frontCeiling : backFloor;
        addPart(frame, lowerTexture, frontFloor, backFloor, middle + rowOffset, DoomMapDynamicState::LOWER);
    }
    if (hasTexture(middleTexture))
    {
        const ColumnRuns &columns = runsOf(runs, media, middleTexture);
        const long height = media.getTexture(middleTexture).getHeight();
        const double low = maximum(frontFloor, backFloor);
        const double high = minimum(frontTop, backCeiling);
        const double middle = line.hasFlag(DoomLineFlag::LOWER_TEXTURE_UNPEGGED) ? low + height : high;
        addMaskedPart(frame, columns, low, high, middle + rowOffset, height);
    }
}

/**
A part of a wall that repeats its texture, empty when it is missing
*/
void DoomMapSurfaces::addPart(const SegFrame &frame, const String &texture, double bottom, double top,
                              double middle, long sidePart)
{
    if (top <= bottom)
    {
        return;
    }
    String image;

    if (hasTexture(texture))
    {
        image = texture;
    }
    surfaces.add(frame.quad(image, frame.getFirstColumn(), frame.getFirstColumn() + frame.getLength(), bottom, top,
                            middle, sidePart));
}

/**
The opaque texels of a texture shown once between the heights middle - height and middle, cut to bottom and top
*/
void DoomMapSurfaces::addMaskedPart(const SegFrame &frame, const ColumnRuns &runs, double bottom, double top,
                                    double middle, long height)
{
    const long width = runs.getWidth();
    const double first = frame.getFirstColumn();
    const double last = first + frame.getLength();
    if (width == 0 || top <= bottom || height <= 0 || last <= first)
    {
        return;
    }
    double from = first;
    while (from < last)
    {
        // The columns from "from" up to "to" with the same runs as the column of "from"
        const long column = ((((long)(floor(from))) % width) + width) % width;
        double to = minimum(floor(from) + 1.0, last);
        while (to < last && runs.sameRuns(column, ((((long)(floor(to))) % width) + width) % width))
        {
            to = minimum(to + 1.0, last);
        }
        const ArrayList<long> &columnRuns = runs.getRuns(column);
        for (long r = 0; r + 1 < columnRuns.size(); r += 2)
        {
            const double runTop = minimum(middle - columnRuns.get(r), top);
            const double runBottom = maximum(middle - columnRuns.get(r + 1), bottom);
            if (runBottom < runTop)
            {
                surfaces.add(frame.quad(runs.getName(), from, to, runBottom, runTop, middle,
                                        DoomMapDynamicState::MIDDLE));
            }
        }
        from = to;
    }
}

const DoomMapSurfaces::ColumnRuns &DoomMapSurfaces::runsOf(ArrayList<ColumnRuns> &runs,
                                                           const DoomMapMedia &media, const String &texture)
{
    for (long i = 0; i < runs.size(); i++)
    {
        if (runs.get(i).getName().equalsIgnoreCase(texture))
        {
            return runs.get(i);
        }
    }
    runs.add(ColumnRuns(texture, media.getTexture(texture)));
    return runs.get(((long)(runs.size())) - 1);
}
