#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadWorkspace.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadPersistence.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"

using jackson::databind::JsonNode;

static const char *const SCENES = VITRAL_TEST_DATA_DIR "/sketchpad/scenes";
static const char *const EXPECTED = VITRAL_TEST_DATA_DIR "/sketchpad/expected/";
static const char *const DEMO = "historical";
static const double TOLERANCE = 1e-5;
// As the clock of a slow shell
static const double FRAME = 40.0;

/**
Plays the scenes of the historical demo, step by step, and compares what
remains with the files in `etc/sketchpad/expected`: the drawing, with its ids,
and the strokes of the scope. With `SKETCHPAD_UPDATE_EXPECTED` set the files
are written instead; look at the drawings before keeping them.
*/
class SketchpadHistoricalTest : public testing::TestWithParam<std::string> {
  protected:
    java::String problem;
    SketchpadSolveReport report;

    JsonNode play(const char *scene)
    {
        SketchpadWorkspace workspace(SketchpadSceneLibrary("", SCENES));
        SketchpadDemoPlayer &player = workspace.getPlayer();
        EXPECT_TRUE(player.start(DEMO, 0.0, "test").isOk());
        const long index = player.findScene(scene);
        EXPECT_GE(index, 0) << scene;
        EXPECT_TRUE(player.goTo(index).isOk());
        EXPECT_GT(player.getStepCount(), 0);
        double time = 0.0;
        while ( player.getStepIndex() < player.getStepCount() ) {
            time += FRAME;
            workspace.setTime(time);
        }
        EXPECT_EQ(index, player.getSceneIndex());
        problem = player.getProblem();
        SketchpadSession &session = *player.getSession();
        for ( int i = 0; i < 1000 && session.idle(); i++ ) {
        }
        report = session.getDocument().getReport();
        JsonNode result = JsonNode::newObject();
        result.put("drawing", SketchpadPersistence::writeDocument(session.getDocument()));
        JsonNode strokes = JsonNode::newArray();
        const java::ArrayList<SketchpadStroke> &own = session.getDisplayFile().getStrokes();
        for ( long i = 0; i < own.size(); i++ ) {
            const SketchpadStroke &stroke = own.get(i);
            JsonNode numbers = JsonNode::newArray();
            numbers.add(JsonNode::newIntegralNumber(stroke.getView()));
            numbers.add(JsonNode::newIntegralNumber(stroke.getStrokeClass()));
            numbers.add(JsonNode::newIntegralNumber(stroke.getEntityId()));
            const double places[] = {stroke.getStartX(), stroke.getStartY(), stroke.getEndX(), stroke.getEndY()};
            for ( double place : places ) {
                numbers.add(JsonNode::newNumber(std::floor(place * 1e6 + 0.5) / 1e6));
            }
            strokes.add(numbers);
        }
        result.put("strokes", strokes);
        return result;
    }

    /** @return where two trees are different, or an empty text */
    static std::string findDifference(const JsonNode &a, const JsonNode &b, const std::string &path)
    {
        if ( a.isNumber() && b.isNumber() ) {
            const double x = a.asDouble();
            const double y = b.asDouble();
            return std::fabs(x - y) <= TOLERANCE * std::fmax(1.0, std::fabs(x)) ? "" :
                path + ": " + std::to_string(x) + " and " + std::to_string(y);
        }
        if ( a.isArray() || a.isObject() ) {
            if ( a.size() != b.size() || a.isArray() != b.isArray() ) {
                return path + ": different sizes, " + std::to_string(a.size()) + " and " + std::to_string(b.size());
            }
            java::Iterator<java::String> names = a.fieldNames();
            for ( long i = 0; i < a.size(); i++ ) {
                const std::string name = a.isArray() ? std::to_string(i) : std::string(names.next().c_str());
                const std::string found = a.isArray() ? findDifference(a.path(i), b.path(i), path + "/" + name) :
                    findDifference(a.path(name.c_str()), b.path(name.c_str()), path + "/" + name);
                if ( !found.empty() ) {
                    return found;
                }
            }
            return "";
        }
        const java::String left = JsonWriter::toString(a);
        const java::String right = JsonWriter::toString(b);
        return left.equals(right) ? "" : path + ": " + left.c_str() + " and " + right.c_str();
    }
};

TEST_P(SketchpadHistoricalTest, given_shippedScript_when_played_then_drawingIsTheExpectedOne)
{
    // 1. Arrange
    const std::string scene = GetParam();
    const java::String fileName = (std::string(EXPECTED) + scene + ".json").c_str();
    const bool impossible = scene == "truss" || scene == "arch" || scene == "cantilever" || scene == "edge-cases";

    // Action
    const JsonNode actual = play(scene.c_str());

    // Assert
    EXPECT_STREQ("", problem.c_str());
    EXPECT_NE(SketchpadSolveReport::DIVERGENT, report.getStatus());
    EXPECT_NE(SketchpadSolveReport::UNFINISHED, report.getStatus());
    EXPECT_EQ(impossible, report.getMaximumResidual() > 1e-8) << report.getMaximumResidual();
    if ( getenv("SKETCHPAD_UPDATE_EXPECTED") != nullptr ) {
        ASSERT_TRUE(SketchpadPersistence::writeFile(fileName, JsonWriter::toString(actual)).isOk());
        return;
    }
    JsonNode expected;
    ASSERT_TRUE(SketchpadPersistence::readTree(fileName, expected).isOk()) << fileName.c_str();
    EXPECT_EQ("", findDifference(expected, actual, ""));
}

TEST_P(SketchpadHistoricalTest, given_shippedScript_when_playedTwice_then_drawingsAreIdentical)
{
    // Action
    const java::String first = JsonWriter::toString(play(GetParam().c_str()));
    const java::String second = JsonWriter::toString(play(GetParam().c_str()));

    // Assert
    EXPECT_TRUE(first.equals(second));
}

static std::string
toTestName(const testing::TestParamInfo<std::string> &info)
{
    std::string name = info.param;
    for ( char &c : name ) {
        c = c == '-' ? '_' : c;
    }
    return name;
}

static const std::string NAMES[] = {"square", "flange", "hexagons", "peaucellier", "linkages", "dimensions", "truss",
    "arch", "cantilever", "clock", "delay-line", "circuit", "faces", "johnson-chair", "johnson-house", "roberts-blocks",
    "edge-cases"};
INSTANTIATE_TEST_SUITE_P(Scenes, SketchpadHistoricalTest, testing::ValuesIn(NAMES), toTestName);
