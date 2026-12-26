#include <cmath>
#include <cstdlib>

#include <gtest/gtest.h>
#include <unistd.h>

#include "jackson/databind/ObjectMapper.h"
#include "java/io/FileOutputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadCommandInterpreter.h"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadWorkspace.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadCaptureImage.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadPersistence.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"

using jackson::databind::JsonNode;
typedef SketchpadEntityKind K;

static const char *const VIEWS[] = {"top", "front", "side", "perspective"};

/**
Example 12 of the plan: the drawings of Johnson, made with the pen in the
four views. With the folder SKETCHPAD_SCENES the scenes stay there, and with
SKETCHPAD_CAPTURE also their images.
*/
class SketchpadJohnsonTest : public testing::Test {
  protected:
    java::String folder;
    bool keeping;
    SketchpadWorkspace *workspace;

    void SetUp() override
    {
        char name[] = "/tmp/sketchpadTestXXXXXX";
        keeping = getenv("SKETCHPAD_SCENES") != nullptr;
        folder = keeping ? getenv("SKETCHPAD_SCENES") : mkdtemp(name);
        workspace = new SketchpadWorkspace(SketchpadSceneLibrary(folder, ""));
    }
    void TearDown() override
    {
        delete workspace;
        if ( !keeping ) {
            const java::String command = java::String("rm -r ") + folder;
            EXPECT_EQ(0, system(command.c_str()));
        }
    }

    SketchpadDocument &document() { return workspace->getUserSession().getDocument(); }
    JsonNode run(const char *command, const java::String &arguments = "{}")
    {
        jackson::databind::ObjectMapper mapper;
        JsonNode data = JsonNode::newObject();
        const JsonNode tree = mapper.readTree(arguments);
        EXPECT_STREQ("", mapper.getReadProblem().c_str()) << arguments.c_str();
        const SketchpadResult result =
            SketchpadCommandInterpreter(nullptr, workspace).execute(command, tree, data);
        EXPECT_TRUE(result.isOk()) << command << arguments.c_str() << ": " << result.getMessage().c_str();
        return data;
    }
    void pen(const char *view, double x, double y, double z, const char *button, const char *more = "")
    {
        run("pen_script", java::String::format("{\"steps\":[{\"view\":\"%s\",\"point\":[%.17g,%.17g,%.17g],"
            "\"button\":\"%s\"%s}]}", view, x, y, z, button, more));
    }
    JsonNode pick(const char *view, double x, double y, double z)
    {
        return run("entity3_pick", java::String::format("{\"view\":\"%s\",\"point\":[%.17g,%.17g,%.17g]}", view, x,
            y, z));
    }
    java::String drawing() { return JsonWriter::toString(SketchpadPersistence::writeModel(document().getModel())); }
    long count(K::Value kind)
    {
        return document().getModel().getEntities(document().getCurrentPictureId(), kind).size();
    }
    void capture(const char *name)
    {
        if ( getenv("SKETCHPAD_CAPTURE") != nullptr ) {
            const java::String path = java::String(getenv("SKETCHPAD_CAPTURE")) + "/" + name + ".png";
            java::FileOutputStream file(path.c_str());
            SketchpadCaptureImage::writePng(workspace->getUserSession().getDisplayFile(), 900, file);
        }
    }

    void drawChair()
    {
        run("picture_create", "{\"name\":\"chair\",\"three_dimensional\":true}");
        // The seat, from above
        pen("top", -1, -1, 0, "draw");
        pen("top", 1, -1, 0, "draw");
        pen("top", 1, 1, 0, "draw");
        pen("top", -1, 1, 0, "draw");
        pen("top", -1, -1, 0, "stop");
        // The legs, from the front: the second vertex of each corner is that of the back
        for ( int x = -1; x <= 1; x += 2 ) {
            pen("front", x, -1, 0, "draw");
            pen("front", x, -1, -2, "stop");
            pen("front", x, 1, 0, "draw", ",\"candidate\":1");
            pen("front", x, 1, -2, "stop", ",\"free\":true");
        }
        // The back, a little inclined, from the side
        pen("side", 1, 1, 0, "draw");
        pen("side", 1, 1.4, 2, "stop");
        pen("side", -1, 1, 0, "draw", ",\"candidate\":1");
        pen("side", -1, 1.4, 2, "stop", ",\"free\":true");
        pen("front", -1, 1.4, 2, "draw");
        pen("front", 1, 1.4, 2, "stop");
        // The bar between its two sides, in the perspective
        pen("perspective", -1, 1.24, 1.2, "draw");
        pen("perspective", 1, 1.24, 1.2, "stop");
        // The seat stays: if not, the bar could pull its corners when the back changes
        pen("top", 1, 1, 0, "fix");
        pen("top", -1, 1, 0, "fix");
    }

    void drawHouse()
    {
        static const double CORNERS[][2] = {{-1.5, -1}, {1.5, -1}, {1.5, 1}, {-1.5, 1}};
        run("picture_create", "{\"name\":\"house\",\"three_dimensional\":true}");
        for ( int level = 0; level < 2; level++ ) {
            run("view3_set", java::String::format("{\"view\":\"top\",\"work_plane\":%d}", 2 * level));
            for ( int i = 0; i < 4; i++ ) {
                // The vertices of the upper floor are not those below them
                const double *a = CORNERS[i];
                const double *b = CORNERS[(i + 1) % 4];
                pen("top", a[0], a[1], 0, "draw", i == 0 ? ",\"free\":true" : "");
                pen("top", b[0], b[1], 0, "stop", i < 3 ? ",\"free\":true" : "");
            }
        }
        run("view3_set", "{\"view\":\"top\",\"work_plane\":3}");
        pen("top", -1.5, 0, 0, "draw");
        pen("top", 1.5, 0, 0, "stop");
        for ( int i = 0; i < 4; i++ ) {
            const double *a = CORNERS[i];
            pen("perspective", a[0], a[1], 0, "draw");
            pen("perspective", a[0], a[1], 2, "stop");
            pen("perspective", a[0], a[1], 2, "draw");
            pen("perspective", a[0], 0, 3, "stop");
        }
    }

    void saveAndCheck(const char *name, const char *title)
    {
        run("scene_save", java::String::format("{\"name\":\"%s\",\"title\":\"%s\",\"replace\":true,\"description\":"
            "\"Drawn with the pen in the four views, as in Sketchpad III (T. E. Johnson, 1963)\",\"script\":["
            "{\"command\":\"view3_set\",\"arguments\":{\"view\":\"perspective\",\"azimuth\":-30},\"ms\":1500,"
            "\"caption\":\"The perspective turns, the drawing does not change\"},"
            "{\"command\":\"view3_set\",\"arguments\":{\"view\":\"perspective\",\"azimuth\":0},\"ms\":1500},"
            "{\"command\":\"view3_set\",\"arguments\":{\"view\":\"perspective\",\"azimuth\":-60,\"distance\":6,"
            "\"aperture\":0.6},\"ms\":1500,\"caption\":\"More convergence\"}]}", name, title));
        const java::String before = drawing();
        const java::String seen = workspace->getUserSession().getDisplayFile().toText();

        run("scene_load", java::String("{\"name\":\"") + name + "\"}");
        EXPECT_STREQ(before.c_str(), drawing().c_str());
        EXPECT_STREQ(seen.c_str(), workspace->getUserSession().getDisplayFile().toText().c_str());

        run("demo_save", java::String("{\"name\":\"turn\",\"scenes\":[{\"scene\":\"") + name + "\",\"seconds\":9}]}");
        run("demo_start", "{\"name\":\"turn\"}");
        workspace->setTime(workspace->getTime() + 5000);
        const JsonNode status = run("demo_status");
        EXPECT_EQ(3, status.path("step").asInt());
        EXPECT_TRUE(status.path("problem").isMissingNode()) << status.path("problem").asText().c_str();
        EXPECT_NEAR(6, workspace->getVisibleSession().getDocument().getViewSet().getView(
            SketchpadView3::PERSPECTIVE).getDistance(), 1e-12);
        run("demo_stop");
        run("demo_delete", "{\"name\":\"turn\"}");
    }

    void checkSameEntity(double x, double y, double z, int expected)
    {
        for ( const char *view : VIEWS ) {
            const JsonNode found = pick(view, x, y, z);
            EXPECT_EQ(expected, found.path("id").asInt()) << view;
            EXPECT_STREQ(view, found.path("view").asText().c_str());
        }
    }
};

TEST_F(SketchpadJohnsonTest, given_chairByPen_when_editedInTheFront_then_allTheViewsShowIt)
{
    // 1. Arrange
    drawChair();
    const SketchpadModel &model = document().getModel();
    ASSERT_EQ(12, count(K::LINE3));
    ASSERT_EQ(12, count(K::POINT3));
    ASSERT_EQ(2, count(K::CONSTRAINT));
    capture("johnson-chair-before");

    // Action: the top of the back goes up, in the front view
    const int rail = pick("front", 0, 0, 2).path("id").asInt();
    ASSERT_TRUE(model.isKind(rail, K::LINE3));
    pen("front", 0, 0, 2, "move");
    pen("front", 0, 0, 2.25, "stop");

    // Assert: only the coordinate that changed there
    for ( int i = 0; i < 2; i++ ) {
        const SketchpadEntity &end = *model.get(model.get(rail)->getReference(i));
        EXPECT_NEAR(i == 0 ? -1 : 1, end.getX(), 1e-9);
        EXPECT_NEAR(1.4, end.getY(), 1e-9);
        EXPECT_NEAR(2.25, end.getZ(), 1e-9);
    }
    EXPECT_LE(document().getReport().getMaximumResidual(), 1e-9);
    // The bar followed its sides; the seat and the legs did not move
    EXPECT_NEAR(1, pick("top", 1, 1, 0).path("point").path(1L).asDouble(), 1e-9);
    const JsonNode vertices = run("picture_get").path("entities");
    int low = 0;
    for ( long i = 0; i < vertices.size(); i++ ) {
        const SketchpadEntity &entity = *model.get(vertices.path(i).path("id").asInt());
        if ( entity.getKind() == K::POINT3 && entity.getZ() < 0.5 ) {
            low++;
            EXPECT_NEAR(1, std::fabs(entity.getX()), 1e-9);
            EXPECT_NEAR(1, std::fabs(entity.getY()), 1e-9);
            EXPECT_NEAR(0, entity.getZ() * (entity.getZ() + 2), 1e-9);
        }
    }
    EXPECT_EQ(8, low);
    // What the other views show there now
    EXPECT_TRUE(model.isKind(pick("side", 1, 1.4, 2.25).path("id").asInt(), K::POINT3));
    EXPECT_EQ(rail, pick("perspective", 0, 1.4, 2.25).path("id").asInt());
    EXPECT_EQ(rail, pick("top", 0, 1.4, 0).path("id").asInt());

    // The right side of the back is the same in the four views
    // (from above it is short: the pen needs it larger)
    run("view3_set", "{\"view\":\"top\",\"center\":[1,1.2],\"half_size\":1}");
    const int side = pick("side", 1, 1.1, 0.5625).path("id").asInt();
    ASSERT_TRUE(model.isKind(side, K::LINE3));
    checkSameEntity(1, 1.1, 0.5625, side);

    // The perspective controls do not change the drawing
    const java::String before = drawing();
    run("view3_set", "{\"view\":\"perspective\",\"azimuth\":-35,\"elevation\":20,\"distance\":7,\"aperture\":0.55}");
    EXPECT_STREQ(before.c_str(), drawing().c_str());
    checkSameEntity(1, 1.1, 0.5625, side);
    run("view3_set", "{\"view\":\"perspective\",\"azimuth\":-60,\"elevation\":25,\"distance\":12,\"aperture\":0.3}");
    run("view3_set", "{\"view\":\"top\",\"center\":[0,0],\"half_size\":3.5}");
    EXPECT_STREQ("", model.validate().c_str());
    capture("johnson-chair");

    // All was steps that can be undone and done again
    int steps = 0;
    const java::String after = drawing();
    while ( count(K::POINT3) > 0 && document().undo().isOk() ) {
        steps++;
    }
    EXPECT_EQ(0, count(K::POINT3));
    EXPECT_EQ(15, steps);
    for ( int i = 0; i < steps; i++ ) {
        EXPECT_TRUE(document().redo().isOk());
    }
    EXPECT_STREQ(after.c_str(), drawing().c_str());
    saveAndCheck("johnson-chair", "The chair of Johnson");
}

TEST_F(SketchpadJohnsonTest, given_houseByPen_when_theRidgeMovesInTheFront_then_theRoofIsTheSameInAllTheViews)
{
    // 1. Arrange
    drawHouse();
    const SketchpadModel &model = document().getModel();
    ASSERT_EQ(17, count(K::LINE3));
    ASSERT_EQ(10, count(K::POINT3));
    const int ridge = pick("front", 0, 0, 3).path("id").asInt();
    ASSERT_TRUE(model.isKind(ridge, K::LINE3));

    // Action
    pen("front", 0, 0, 3, "move");
    pen("front", 0, 0, 2.75, "stop");

    // Assert
    for ( int i = 0; i < 2; i++ ) {
        const SketchpadEntity &end = *model.get(model.get(ridge)->getReference(i));
        EXPECT_NEAR(i == 0 ? -1.5 : 1.5, end.getX(), 1e-9);
        EXPECT_NEAR(0, end.getY(), 1e-9);
        EXPECT_NEAR(2.75, end.getZ(), 1e-9);
    }
    const int slope = pick("perspective", 1.5, -0.5, 2.375).path("id").asInt();
    ASSERT_TRUE(model.isKind(slope, K::LINE3));
    checkSameEntity(1.5, -0.5, 2.375, slope);
    EXPECT_STREQ("", model.validate().c_str());
    capture("johnson-house");
    saveAndCheck("johnson-house", "The house of Johnson");

    // The same work gives the same drawing
    const java::String first = drawing();
    delete workspace;
    workspace = new SketchpadWorkspace(SketchpadSceneLibrary(folder, ""));
    drawHouse();
    pen("front", 0, 0, 3, "move");
    pen("front", 0, 0, 2.75, "stop");
    EXPECT_STREQ(first.c_str(), drawing().c_str());
}

TEST_F(SketchpadJohnsonTest, given_commandsOfTheSpace_when_calledWithGoodAndBadArguments_then_answerAsTheOthers)
{
    // 1. Arrange
    jackson::databind::ObjectMapper mapper;
    run("picture_create", "{\"name\":\"arm\",\"three_dimensional\":true}");
    const int arm = document().getCurrentPictureId();
    const int a = run("point3_create", "{\"point\":[0,0,0]}").path("id").asInt();
    const int line = run("line3_create", java::String::format("{\"start\":%d,\"end\":[1,0,0]}", a)).path("id").asInt();
    const int b = document().getModel().get(line)->getReference(1);
    run("attacher_set", java::String::format("{\"id\":%d,\"attacher\":true}", b));
    const int number = run("distance3_create", java::String::format("{\"start\":%d,\"end\":%d}", a, b)).path(
        "id").asInt();

    // Action and assert
    EXPECT_NEAR(1, document().getModel().get(number)->getValue(0), 1e-12);
    run("constraint_create", java::String::format("{\"type\":\"fixed_distance\",\"variables\":[%d,%d]}", a, b));
    run("point3_move", java::String::format("{\"id\":%d,\"position\":[0,0,1]}", line));
    EXPECT_NEAR(1, document().getModel().get(b)->getZ(), 1e-12);
    run("picture_create", "{\"name\":\"host\",\"three_dimensional\":true}");
    const int instance = run("instance3_create", java::String::format(
        "{\"master\":%d,\"position\":[1,1,0],\"scale\":2,\"rotation\":[0,0,90]}", arm)).path("id").asInt();
    const int point = document().getModel().getEntities(document().getCurrentPictureId(), K::POINT3).get(0);
    EXPECT_NEAR(3, document().getModel().get(point)->getY(), 1e-9);
    run("instance3_set", java::String::format("{\"id\":%d,\"scale\":1}", instance));
    EXPECT_NEAR(2, document().getModel().get(point)->getY(), 1e-9);
    const JsonNode views = run("view3_set", "{\"layout\":\"side\",\"presentation\":\"visible_lines\"}");
    EXPECT_STREQ("side", views.path("layout").asText().c_str());
    EXPECT_STREQ("visible_lines", views.path("views").path(2L).path("presentation").asText().c_str());

    // It can say that they are wrong, and changes nothing
    const java::String before = JsonWriter::toString(SketchpadPersistence::writeDocument(document()));
    const char *wrong[][2] = {
        {"point3_create", "{\"point\":[0,0]}"}, {"point3_create", "{\"point\":999}"},
        {"line3_create", "{\"start\":[0,0,0],\"end\":999}"}, {"line3_create", "{\"start\":[0,0,0],\"end\":[1,1]}"},
        {"instance3_create", "{\"master\":999,\"position\":[0,0,0]}"},
        {"instance3_create", "{\"master\":\"arm\",\"position\":[0,0,0],\"scale\":-1}"},
        {"instance3_set", "{\"id\":999}"}, {"point3_move", "{\"id\":1,\"position\":[1,1,1]}"},
        {"distance3_create", "{\"start\":1,\"end\":1}"}, {"view3_set", "{\"view\":\"left\"}"},
        {"view3_set", "{\"layout\":\"three\"}"}, {"view3_set", "{\"half_size\":2}"},
        {"view3_set", "{\"view\":\"top\",\"half_size\":0}"}, {"view3_set", "{\"view\":\"top\",\"azimuth\":0}"},
        {"view3_set", "{\"view\":\"perspective\",\"elevation\":91}"}, {"view3_set", "{\"presentation\":\"x\"}"},
        {"entity3_pick", "{\"view\":\"top\",\"point\":[0,0,0]}"}, {"entity_pick", "{\"x\":0,\"y\":0}"},
        {"pen_script", "{\"steps\":[{\"view\":\"front\",\"point\":[0,0,0],\"button\":\"draw\"}]}"},
        {"pen_script", "{\"steps\":[{\"at\":[0,0],\"button\":\"text\"}]}"}
    };
    for ( const char *const(&one)[2] : wrong ) {
        JsonNode data = JsonNode::newObject();
        EXPECT_FALSE(SketchpadCommandInterpreter(nullptr, workspace).execute(one[0], mapper.readTree(one[1]),
            data).isOk()) << one[0] << one[1];
        EXPECT_STREQ(before.c_str(), JsonWriter::toString(SketchpadPersistence::writeDocument(document())).c_str())
            << one[0] << one[1];
    }
}
