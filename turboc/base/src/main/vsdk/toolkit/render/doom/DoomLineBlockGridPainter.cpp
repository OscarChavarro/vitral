#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomLineBlockGridPainter.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLine.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/render/doom/DoomBspLeafPainter.h"
#include "vsdk/toolkit/render/doom/DoomBspNodePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

const double DoomLineBlockGridPainter::GRID_WIDTH = 1.0;
const double DoomLineBlockGridPainter::BORDER_WIDTH = 2.0;
const double DoomLineBlockGridPainter::BLOCK_FRAME_WIDTH = 3.0;
const double DoomLineBlockGridPainter::BLOCK_VEIL_OPACITY = 0.25;
const double DoomLineBlockGridPainter::LINE_WIDTH = 2.0;
const double DoomLineBlockGridPainter::BLOCK_LINE_WIDTH = 5.0;
const double DoomLineBlockGridPainter::ORIGIN_SIZE = 12.0;
const double DoomLineBlockGridPainter::LABEL_GAP = 6.0;
const ColorRgb DoomLineBlockGridPainter::GRAY(0.55, 0.55, 0.55);
const ColorRgb DoomLineBlockGridPainter::WHITE(1.0, 1.0, 1.0);
const ColorRgb DoomLineBlockGridPainter::CYAN(0.0, 1.0, 1.0);
const ColorRgb DoomLineBlockGridPainter::YELLOW(1.0, 1.0, 0.0);
const ColorRgb DoomLineBlockGridPainter::RED(1.0, 0.3, 0.25);

ArrayList<long> DoomLineBlockGridPainter::getSelectedBlocks(const DoomLineBlockGrid &grid, long block, long list)
{
    ArrayList<long> blocks;
    long i;

    if (list >= 0)
    {
        return grid.getBlocksOfList(list);
    }
    if (block >= 0)
    {
        if (block < grid.getBlockCount())
        {
            blocks.add(block);
        }
        return blocks;
    }
    for (i = 0; i < grid.getBlockCount(); i++)
    {
        blocks.add(i);
    }
    return blocks;
}

long DoomLineBlockGridPainter::getSelectedLine(const DoomLineBlockGrid &grid, long list, long word)
{
    const ArrayList<long> starts = grid.getListStarts();

    if (list < 0 || list >= starts.size() || word < 0)
    {
        return -1;
    }
    const ArrayList<long> words = grid.getListWords(starts.get(list));
    if (word < words.size())
    {
        return words.get(word);
    }
    return -1;
}

BOOLEAN DoomLineBlockGridPainter::isOneSided(const DoomMap &map, long line)
{
    return map.getLineSector(line, 0) == DoomMap::NO_SECTOR || map.getLineSector(line, 1) == DoomMap::NO_SECTOR;
}

void DoomLineBlockGridPainter::paintGrid(Gizmo3DDrawList *outRef, const DoomLineBlockGrid &grid, double height,
                                         const Camera &camera)
{
    long column;
    long row;

    if (grid.getBlockCount() <= 0)
    {
        return;
    }
    const CameraRaySampler view(camera);
    const double nearPlane = camera.getNearPlaneDistance();
    const Bounds2Di bounds = grid.getBounds();
    const double left = bounds.getMinimum().x();
    const double bottom = bounds.getMinimum().y();
    const double right = bounds.getMaximum().x();
    const double top = bounds.getMaximum().y();
    ArrayList<Vector3Dd> triangles;

    for (column = 1; column < grid.getColumns(); column++)
    {
        const double x = left + column * (double)DoomLineBlockGrid::BLOCK_SIZE;
        DoomBspNodePainter::addBand(&triangles, Vector2Dd(x, bottom), Vector2Dd(x, top), height, GRID_WIDTH, FALSE,
                                    view, nearPlane);
    }
    for (row = 1; row < grid.getRows(); row++)
    {
        const double y = bottom + row * (double)DoomLineBlockGrid::BLOCK_SIZE;
        DoomBspNodePainter::addBand(&triangles, Vector2Dd(left, y), Vector2Dd(right, y), height, GRID_WIDTH, FALSE,
                                    view, nearPlane);
    }
    addAll(outRef, &triangles, GRAY, 1.0);

    addFrame(&triangles, bounds, height, BORDER_WIDTH, view, nearPlane);
    const Vector2Dd origin(left, bottom);
    const double half = ORIGIN_SIZE / 2.0 * DoomBspNodePainter::unitsPerPixel(origin, height, view, nearPlane);
    addSquare(&triangles, origin, half, height);
    addAll(outRef, &triangles, WHITE, 1.0);
}

void DoomLineBlockGridPainter::paintBlocks(Gizmo3DDrawList *outRef, const DoomLineBlockGrid &grid,
                                           const ArrayList<long> &blocks, double height, const Camera &camera)
{
    const CameraRaySampler view(camera);
    const double nearPlane = camera.getNearPlaneDistance();
    ArrayList<Vector3Dd> triangles;
    long i;

    for (i = 0; i < blocks.size(); i++)
    {
        const Bounds2Di bounds = grid.getBlockBounds(blocks.get(i));
        const Vector2Dd minimum(bounds.getMinimum().x(), bounds.getMinimum().y());
        const Vector2Dd maximum(bounds.getMaximum().x(), bounds.getMaximum().y());
        addQuadrilateral(&triangles, height, minimum, Vector2Dd(maximum.x(), minimum.y()), maximum,
                         Vector2Dd(minimum.x(), maximum.y()));
    }
    addAll(outRef, &triangles, CYAN, BLOCK_VEIL_OPACITY);
    for (i = 0; i < blocks.size(); i++)
    {
        addFrame(&triangles, grid.getBlockBounds(blocks.get(i)), height, BLOCK_FRAME_WIDTH, view, nearPlane);
    }
    addAll(outRef, &triangles, CYAN, 1.0);
}

void DoomLineBlockGridPainter::paintLines(Gizmo3DDrawList *outRef, const DoomMap &map, const ArrayList<long> &lines,
                                          long selectedLine, double width, double height, const Camera &camera)
{
    const CameraRaySampler view(camera);
    const double nearPlane = camera.getNearPlaneDistance();
    ArrayList<Vector3Dd> triangles;
    int pass;
    long i;

    for (pass = 0; pass < 2; pass++)
    {
        for (i = 0; i < lines.size(); i++)
        {
            const long line = lines.get(i);
            if (line < map.getLines().size() && line != selectedLine && isOneSided(map, line) == (pass == 1))
            {
                addLine(&triangles, map, line, height, width, view, nearPlane);
            }
        }
        if (pass == 0)
        {
            addAll(outRef, &triangles, YELLOW, 1.0);
        }
        else
        {
            addAll(outRef, &triangles, RED, 1.0);
        }
    }
    if (selectedLine >= 0 && selectedLine < map.getLines().size())
    {
        addLine(&triangles, map, selectedLine, height, width, view, nearPlane);
        addAll(outRef, &triangles, WHITE, 1.0);
    }
}

void DoomLineBlockGridPainter::paintLabels(Gizmo2DDrawList *outRef, const DoomLineBlockGrid &grid, const DoomMap &map,
                                           const ArrayList<long> &blocks, const ArrayList<long> &lines,
                                           long selectedLine, double height, Camera *cameraRef)
{
    long i;

    if (grid.getBlockCount() <= 0)
    {
        return;
    }
    const Vector2Di origin = grid.getOrigin();
    // C++ port note: one String temporary per statement (gcc 2.7.2)
    String originName("origin ");
    originName += pointName(origin);
    addLabel(outRef, origin.x(), origin.y(), height, cameraRef, originName, WHITE);
    for (i = 0; i < blocks.size(); i++)
    {
        const Bounds2Di bounds = grid.getBlockBounds(blocks.get(i));
        String blockName("block ");
        blockName += String::valueOf(blocks.get(i));
        addLabel(outRef, bounds.getMinimum().x(), bounds.getMinimum().y(), height, cameraRef, blockName, CYAN);
    }
    for (i = 0; i < lines.size(); i++)
    {
        const long line = lines.get(i);
        if (line >= map.getLines().size())
        {
            continue;
        }
        const DoomLine &l = map.getLines().get(line);
        const Vector2Di &start = map.getVertices().get(l.getStartVertex());
        const Vector2Di &end = map.getVertices().get(l.getEndVertex());
        /// BORROW: `RED`, `WHITE`, `YELLOW`; valid in this function; never deleted here.
        const ColorRgb *colorRef = &YELLOW;
        if (line == selectedLine)
        {
            colorRef = &WHITE;
        }
        else if (isOneSided(map, line))
        {
            colorRef = &RED;
        }
        addLabel(outRef, (start.x() + end.x()) / 2.0, (start.y() + end.y()) / 2.0, height, cameraRef,
                 String::valueOf(line), *colorRef);
    }
}

void DoomLineBlockGridPainter::paintHud(Gizmo2DDrawList *outRef, const DoomLineBlockGrid &grid, const DoomMap &map,
                                        long block, long list, long word)
{
    ArrayList<String> rows;
    ArrayList<ColorRgb> colors;
    long i;

    addHudRows(&rows, &colors, grid, map, block, list, word);
    for (i = 0; i < rows.size(); i++)
    {
        outRef->addOverlayLabel(DoomBspLeafPainter::HUD_MARGIN,
                             DoomBspLeafPainter::HUD_TOP + (i + 1) * DoomBspLeafPainter::HUD_ROW_HEIGHT, rows.get(i),
                             colors.get(i), DoomBspLeafPainter::HUD_FONT_SIZE, Gizmo2DDrawList::Alignment::LOWER_LEFT);
    }
}

ArrayList<String> DoomLineBlockGridPainter::getHudRows(const DoomLineBlockGrid &grid, const DoomMap &map, long block,
                                                       long list, long word)
{
    ArrayList<String> rows;
    ArrayList<ColorRgb> colors;

    addHudRows(&rows, &colors, grid, map, block, list, word);
    return rows;
}

void DoomLineBlockGridPainter::addHudRows(ArrayList<String> *rowsRef, ArrayList<ColorRgb> *colorsRef,
                                          const DoomLineBlockGrid &grid, const DoomMap &map, long block, long list,
                                          long word)
{
    long i;

    if (!grid.hasHeader())
    {
        addRow(rowsRef, colorsRef, String("Block map: no header, the lump is too short"), GRAY);
        return;
    }
    if (block < 0 && list < 0)
    {
        const Bounds2Di bounds = grid.getBounds();
        // C++ port note: one String temporary per statement (gcc 2.7.2)
        String size("Block map: ");
        size += String::valueOf(grid.getColumns());
        size += " x ";
        size += String::valueOf(grid.getRows());
        size += " blocks of ";
        size += String::valueOf((long)DoomLineBlockGrid::BLOCK_SIZE);
        size += " x ";
        size += String::valueOf((long)DoomLineBlockGrid::BLOCK_SIZE);
        addRow(rowsRef, colorsRef, size, WHITE);
        String box("from ");
        box += pointName(bounds.getMinimum());
        box += " to ";
        box += pointName(bounds.getMaximum());
        box += ", ";
        box += String::valueOf(grid.getListStarts().size());
        box += " lists";
        addRow(rowsRef, colorsRef, box, WHITE);
        addRow(rowsRef, colorsRef, String("yellow: two sided lines"), YELLOW);
        addRow(rowsRef, colorsRef, String("red: one sided lines, which stop every body"), RED);
        return;
    }

    const ArrayList<long> blocks = getSelectedBlocks(grid, block, list);
    long shown = list;
    if (list < 0)
    {
        shown = -1;
        if (block < grid.getBlockCount())
        {
            shown = grid.getListIndexOf(grid.getListOffsetOf(block));
        }
    }
    if (list >= 0)
    {
        String title("List ");
        title += String::valueOf(list);
        title += ": ";
        if (blocks.isEmpty())
        {
            title += "no block points to it";
        }
        else
        {
            if (blocks.size() == 1)
            {
                title += "block ";
            }
            else
            {
                title += "blocks ";
            }
            title += numbers(blocks, 0, blocks.size());
        }
        addRow(rowsRef, colorsRef, title, CYAN);
    }
    for (i = 0; i < blocks.size() && i < 2; i++)
    {
        const long b = blocks.get(i);
        const Bounds2Di bounds = grid.getBlockBounds(b);
        String row("Block ");
        row += String::valueOf(b);
        row += ": column ";
        row += String::valueOf(grid.getColumnOf(b));
        row += ", row ";
        row += String::valueOf(grid.getRowOf(b));
        row += ", ";
        row += pointName(bounds.getMinimum());
        row += " to ";
        row += pointName(bounds.getMaximum());
        row += ", offset ";
        row += String::valueOf(grid.getListOffsetOf(b));
        addRow(rowsRef, colorsRef, row, CYAN);
    }
    if (blocks.size() > 2)
    {
        String more("and ");
        more += String::valueOf(blocks.size() - 2);
        more += " blocks more";
        addRow(rowsRef, colorsRef, more, CYAN);
    }
    if (shown < 0)
    {
        addRow(rowsRef, colorsRef, String("the offset is out of the lists"), GRAY);
        return;
    }
    if (list < 0)
    {
        String listName("list ");
        listName += String::valueOf(shown);
        addRow(rowsRef, colorsRef, listName, WHITE);
    }
    const ArrayList<long> words = grid.getListWords(grid.getListStarts().get(shown));
    if (!words.isEmpty() && words.get(0) == DoomLineBlockGrid::LIST_START)
    {
        addRow(rowsRef, colorsRef, String("head 0: the engine checks the line 0 too"), GRAY);
    }
    const ArrayList<long> lines = grid.getLinesOf(blocks);
    ArrayList<long> oneSided;
    ArrayList<long> twoSided;
    for (i = 0; i < lines.size(); i++)
    {
        const long line = lines.get(i);
        if (line < map.getLines().size() && isOneSided(map, line))
        {
            oneSided.add(line);
        }
        else
        {
            twoSided.add(line);
        }
    }
    if (lines.isEmpty())
    {
        addRow(rowsRef, colorsRef, String("no lines"), GRAY);
    }
    addNumberRows(rowsRef, colorsRef, "one sided: ", oneSided, RED);
    addNumberRows(rowsRef, colorsRef, "two sided: ", twoSided, YELLOW);
    if (list >= 0 && word >= 0)
    {
        addRow(rowsRef, colorsRef, wordName(grid, list, word), WHITE);
    }
}

String DoomLineBlockGridPainter::wordName(const DoomLineBlockGrid &grid, long list, long word)
{
    const ArrayList<long> words = grid.getListWords(grid.getListStarts().get(list));
    String name("word ");

    name += String::valueOf(word);
    if (word >= words.size())
    {
        name += ": ";
        name += String::valueOf((long)DoomLineBlockGrid::LIST_END);
        name += ", the end of the list";
        return name;
    }
    if (word == 0 && words.get(0) == DoomLineBlockGrid::LIST_START)
    {
        name += ": 0, the head of the list, read as the line 0";
        return name;
    }
    name += ": line ";
    name += String::valueOf(words.get(word));
    return name;
}

void DoomLineBlockGridPainter::addNumberRows(ArrayList<String> *rowsRef, ArrayList<ColorRgb> *colorsRef, const char *titleRef,
                                             const ArrayList<long> &values, const ColorRgb &color)
{
    long first;

    for (first = 0; first < values.size(); first += NUMBERS_PER_ROW)
    {
        long last = first + NUMBERS_PER_ROW;
        if (last > values.size())
        {
            last = values.size();
        }
        String row;
        if (first == 0)
        {
            row += titleRef;
        }
        row += numbers(values, first, last);
        addRow(rowsRef, colorsRef, row, color);
    }
}

String DoomLineBlockGridPainter::numbers(const ArrayList<long> &values, long first, long last)
{
    String text;
    long i;

    for (i = first; i < last; i++)
    {
        if (i != first)
        {
            text += ", ";
        }
        text += String::valueOf(values.get(i));
    }
    return text;
}

String DoomLineBlockGridPainter::pointName(const Vector2Di &point)
{
    String name("(");

    name += String::valueOf(point.x());
    name += ", ";
    name += String::valueOf(point.y());
    name += ")";
    return name;
}

void DoomLineBlockGridPainter::addRow(ArrayList<String> *rowsRef, ArrayList<ColorRgb> *colorsRef, const String &row,
                                      const ColorRgb &color)
{
    rowsRef->add(row);
    colorsRef->add(color);
}

void DoomLineBlockGridPainter::addLabel(Gizmo2DDrawList *outRef, double x, double y, double height, Camera *cameraRef,
                                        const String &text, const ColorRgb &color)
{
    Vector3Dd point;

    if (cameraRef->projectPoint(Vector3Dd(x, y, height), &point))
    {
        outRef->addOverlayLabel(point.x() + LABEL_GAP, point.y() - LABEL_GAP, text, color, FONT_SIZE,
                             Gizmo2DDrawList::Alignment::LOWER_LEFT);
    }
}

void DoomLineBlockGridPainter::addAll(Gizmo3DDrawList *outRef, ArrayList<Vector3Dd> *trianglesRef, const ColorRgb &color,
                                      double opacity)
{
    if (!trianglesRef->isEmpty())
    {
        outRef->addTriangles(*trianglesRef, color, opacity);
    }
    trianglesRef->clear();
}

void DoomLineBlockGridPainter::addLine(ArrayList<Vector3Dd> *trianglesRef, const DoomMap &map, long line, double height,
                                       double width, const CameraRaySampler &view, double nearPlane)
{
    const DoomLine &l = map.getLines().get(line);
    const Vector2Di &start = map.getVertices().get(l.getStartVertex());
    const Vector2Di &end = map.getVertices().get(l.getEndVertex());

    DoomBspNodePainter::addBand(trianglesRef, Vector2Dd(start.x(), start.y()), Vector2Dd(end.x(), end.y()), height,
                                width, TRUE, view, nearPlane);
}

void DoomLineBlockGridPainter::addFrame(ArrayList<Vector3Dd> *trianglesRef, const Bounds2Di &bounds, double height,
                                        double width, const CameraRaySampler &view, double nearPlane)
{
    int i;
    Vector2Dd corners[4];

    corners[0] = Vector2Dd(bounds.getMinimum().x(), bounds.getMinimum().y());
    corners[1] = Vector2Dd(bounds.getMaximum().x(), bounds.getMinimum().y());
    corners[2] = Vector2Dd(bounds.getMaximum().x(), bounds.getMaximum().y());
    corners[3] = Vector2Dd(bounds.getMinimum().x(), bounds.getMaximum().y());
    for (i = 0; i < 4; i++)
    {
        DoomBspNodePainter::addBand(trianglesRef, corners[i], corners[(i + 1) % 4], height, width, TRUE, view,
                                    nearPlane);
    }
}

void DoomLineBlockGridPainter::addSquare(ArrayList<Vector3Dd> *trianglesRef, const Vector2Dd &center, double half,
                                         double height)
{
    addQuadrilateral(trianglesRef, height, Vector2Dd(center.x() - half, center.y() - half),
                     Vector2Dd(center.x() + half, center.y() - half), Vector2Dd(center.x() + half, center.y() + half),
                     Vector2Dd(center.x() - half, center.y() + half));
}

void DoomLineBlockGridPainter::addQuadrilateral(ArrayList<Vector3Dd> *trianglesRef, double height, const Vector2Dd &a,
                                                const Vector2Dd &b, const Vector2Dd &c, const Vector2Dd &d)
{
    trianglesRef->add(Vector3Dd(a.x(), a.y(), height));
    trianglesRef->add(Vector3Dd(b.x(), b.y(), height));
    trianglesRef->add(Vector3Dd(c.x(), c.y(), height));
    trianglesRef->add(Vector3Dd(a.x(), a.y(), height));
    trianglesRef->add(Vector3Dd(c.x(), c.y(), height));
    trianglesRef->add(Vector3Dd(d.x(), d.y(), height));
}
