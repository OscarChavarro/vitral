#include <cmath>
#include <cstdlib>
#include <string>

#include <gtest/gtest.h>

#include "java/io/ByteArrayOutputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadPersistence.h"
#include "vsdk/toolkit/environment/sketchpad/shell/SketchpadShell.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014ScopeMapping.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014StreamParser.h"

#include "tek4014/Tek4014Session.h"

typedef Tektronix4014ScopeMapping Mapping;

static const char *const SCENES = VITRAL_TEST_DATA_DIR "/sketchpad/scenes";

/** Sketchpad on a terminal without a screen, that answers with recorded reports */
class Terminal4014 {
  private:
    SketchpadWorkspace workspace;
    SketchpadShell shell;
    java::ByteArrayOutputStream stream;
    Tek4014Session session;
    Tektronix4014StreamParser parser;

    static char toByte(int fiveBits) { return static_cast<char>(0x20 | fiveBits); }

  public:
    explicit Terminal4014(bool highResolution)
        : workspace(SketchpadSceneLibrary("", SCENES)), shell(workspace, ""),
          session(shell, &stream, highResolution)
    {
    }

    SketchpadShell &getShell() { return shell; }
    SketchpadDocument &getDocument() { return workspace.getUserSession().getDocument(); }
    const Tektronix4014StreamParser &getParser() const { return parser; }

    void read()
    {
        parser.parse(stream.toByteArray(), stream.size());
        stream.reset();
    }
    void begin()
    {
        session.begin();
        read();
    }
    /**
    A key, or a button of the mouse with 0x80, at an address of 10 bits: the
    terminal must be waiting for it
    */
    void report(int code, int column, int row)
    {
        ASSERT_GT(parser.getNumberOfGraphicInputRequests(), 0);
        const char bytes[] = {static_cast<char>(code), toByte(column >> 5), toByte(column & 31), toByte(row >> 5),
            toByte(row & 31)};
        for ( char value : bytes ) {
            session.receive(static_cast<unsigned char>(value));
        }
        session.refresh();
        read();
    }
};

/** The same actions on a shell without a device */
class PlainShell {
  private:
    SketchpadWorkspace workspace;
    SketchpadShell shell;

  public:
    PlainShell() : workspace(SketchpadSceneLibrary("", SCENES)), shell(workspace, "") {}

    SketchpadShell &getShell() { return shell; }
    SketchpadDocument &getDocument() { return workspace.getUserSession().getDocument(); }
    void press(char key, int column, int row)
    {
        shell.movePointer(Mapping::toScopeX(4 * column), Mapping::toScopeY(4 * row));
        shell.pressKey(key);
    }
};

static bool
isNear(int x, int y, double scopeX, double scopeY, int grid)
{
    return std::abs(x - Mapping::toAddressX(scopeX)) <= grid && std::abs(y - Mapping::toAddressY(scopeY)) <= grid;
}

/**
Each stroke has its line on the screen, within a unit of the grid, and there
are no others. A stroke that the grid makes a point, as a line that goes to the
eye, is at least at the end of a line.
*/
static void
expectSamePicture(const java::ArrayList<SketchpadStroke> &strokes, const Tektronix4014StreamParser &parser,
    int grid, const std::string &name)
{
    const java::ArrayList<Tektronix4014Segment> &segments = parser.getSegments();
    java::ArrayList<bool> used(segments.size());
    for ( long i = 0; i < segments.size(); i++ ) {
        const Tektronix4014Segment &segment = segments.get(i);
        used.add(segment.getStartX() == segment.getEndX() && segment.getStartY() == segment.getEndY());
    }
    for ( long i = 0; i < strokes.size(); i++ ) {
        double ends[4] = {strokes.get(i).getStartX(), strokes.get(i).getStartY(), strokes.get(i).getEndX(),
            strokes.get(i).getEndY()};
        if ( !Mapping::clipToSquare(ends) ) {
            continue;
        }
        const bool isPoint = isNear(Mapping::toAddressX(ends[0]), Mapping::toAddressY(ends[1]), ends[2], ends[3],
            grid - 1);
        bool found = false;
        for ( long j = 0; j < segments.size() && !found; j++ ) {
            const Tektronix4014Segment &segment = segments.get(j);
            const bool first = isNear(segment.getStartX(), segment.getStartY(), ends[0], ends[1], grid);
            const bool last = isNear(segment.getEndX(), segment.getEndY(), ends[2], ends[3], grid);
            found = isPoint ? first || last : !used.get(j) && first && last;
            if ( found && !isPoint ) {
                used.set(j, true);
            }
        }
        EXPECT_TRUE(found) << name << ": stroke " << i;
    }
    for ( long i = 0; i < used.size(); i++ ) {
        EXPECT_TRUE(used.get(i)) << name << ": segment " << i;
    }
}

static void
checkPicture(const char *scene, bool highResolution)
{
    // 1. Arrange: the final drawing of the scene
    Terminal4014 terminal(highResolution);
    jackson::databind::JsonNode tree;
    const java::String fileName = (std::string(VITRAL_TEST_DATA_DIR "/sketchpad/expected/") + scene + ".json").c_str();
    ASSERT_TRUE(SketchpadPersistence::readTree(fileName, tree).isOk());
    ASSERT_TRUE(SketchpadPersistence::readDocument(tree.path("drawing"), terminal.getDocument()).isOk());

    // Action
    terminal.begin();

    // Assert
    SketchpadSession &session = terminal.getShell().getWorkspace().getUserSession();
    ASSERT_GT(session.getDisplayFile().getStrokes().size(), 0);
    expectSamePicture(session.getDisplayFile().getStrokes(), terminal.getParser(), highResolution ? 1 : 4, scene);
    EXPECT_EQ(0, terminal.getParser().getNumberOfInvalidBytes());
    EXPECT_EQ(1, terminal.getParser().getNumberOfGraphicInputRequests());
}

TEST(SketchpadTek4014Test, given_historicalDrawings_when_shown_then_streamHasTheirStrokes)
{
    static const char *const NAMES[] = {"flange", "hexagons", "truss", "faces", "johnson-chair"};
    for ( const char *name : NAMES ) {
        checkPicture(name, true);
        checkPicture(name, false);
    }
}

// Columns and rows of a flange drawn with little care
struct Click {
    char key;
    int column;
    int row;
};
static const Click FLANGE[] = {
    {'d', 200, 600}, {'d', 203, 200}, {'d', 700, 204}, {'d', 696, 400}, {'d', 400, 396}, {'d', 398, 603},
    {'d', 200, 600}, {'s', 200, 600},
    {'h', 202, 400}, {'h', 450, 202}, {'h', 698, 300}, {'h', 550, 398}, {'h', 399, 500}, {'h', 300, 601},
    {'m', 700, 204}, {'s', 740, 160}, {'f', 203, 200}, {'z', 500, 700}, {'Z', 500, 700}, {'a', 500, 700}};

TEST(SketchpadTek4014Test, given_recordedReports_when_flangeIsDrawn_then_modelIsThatOfOtherShells)
{
    // 1. Arrange
    Terminal4014 terminal(true);
    PlainShell plain;
    terminal.begin();

    // Action
    for ( const Click &click : FLANGE ) {
        terminal.report(click.key, click.column, click.row);
        plain.press(click.key, click.column, click.row);
    }

    // Assert
    const SketchpadModel &model = terminal.getDocument().getModel();
    int points = 0;
    int lines = 0;
    const java::ArrayList<int> &own = model.getPicture(terminal.getDocument().getCurrentPictureId())->getEntities();
    for ( long i = 0; i < own.size(); i++ ) {
        points += model.isKind(own.get(i), SketchpadEntityKind::POINT) ? 1 : 0;
        lines += model.isKind(own.get(i), SketchpadEntityKind::LINE) ? 1 : 0;
    }
    EXPECT_EQ(6, points);
    EXPECT_EQ(6, lines);
    EXPECT_LE(terminal.getDocument().getReport().getMaximumResidual(), 1e-9);
    EXPECT_EQ(plain.getDocument().getReport().getMaximumResidual(),
        terminal.getDocument().getReport().getMaximumResidual());
    EXPECT_STREQ(JsonWriter::toString(SketchpadPersistence::writeModel(plain.getDocument().getModel())).c_str(),
        JsonWriter::toString(SketchpadPersistence::writeModel(model)).c_str());
    expectSamePicture(terminal.getShell().getWorkspace().getUserSession().getDisplayFile().getStrokes(),
        terminal.getParser(), 1, "flange");
}

TEST(SketchpadTek4014Test, given_mouseOnMenu_when_placeIsClicked_then_lineIsDrawn)
{
    // 1. Arrange
    Terminal4014 terminal(true);
    terminal.begin();
    const int leftButton = 'l' | 0x80;
    const int rightButton = 'r' | 0x80;

    // Action: DRAW is the first line of the menu
    terminal.report(leftButton, 20, 768);
    ASSERT_EQ(SketchpadButton::DRAW, terminal.getShell().getArmedAction());
    terminal.report(leftButton, 400, 300);
    terminal.report(leftButton, 600, 500);
    terminal.report(rightButton, 600, 500);

    // Assert: two ends and a line
    const SketchpadModel &model = terminal.getDocument().getModel();
    EXPECT_EQ(3, model.getPicture(1)->getEntities().size());
    EXPECT_FALSE(terminal.getShell().getWorkspace().getUserSession().getPen().isMoving());
}
