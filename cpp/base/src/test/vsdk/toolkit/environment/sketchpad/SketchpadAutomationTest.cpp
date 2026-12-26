#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include <gtest/gtest.h>
#include <unistd.h>

#include "jackson/databind/ObjectMapper.h"
#include "java/io/FileOutputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadCommandInterpreter.h"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadMcpTool.h"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadWorkspace.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadCaptureImage.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadPersistence.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"
#include "vsdk/toolkit/io/network/mcp/McpToolRegistry.h"

using jackson::databind::JsonNode;

/**
A workspace with a folder of its own, and an agent that calls the tools with
JSON text.
*/
class SketchpadAutomationTest : public testing::Test {
  protected:
    java::String folder;
    SketchpadWorkspace *workspace;
    McpToolRegistry *registry;

    void SetUp() override
    {
        char name[] = "/tmp/sketchpadTestXXXXXX";
        folder = mkdtemp(name);
        workspace = new SketchpadWorkspace(SketchpadSceneLibrary(folder, ""));
        registry = new McpToolRegistry();
        SketchpadMcpTool::addAll(*registry, *workspace);
    }
    void TearDown() override
    {
        delete registry;
        delete workspace;
        const java::String command = java::String("rm -r ") + folder;
        EXPECT_EQ(0, system(command.c_str()));
    }

    McpToolResult call(const char *tool, const char *arguments = "{}")
    {
        jackson::databind::ObjectMapper mapper;
        const JsonNode tree = mapper.readTree(arguments);
        EXPECT_STREQ("", mapper.getReadProblem().c_str()) << arguments;
        EXPECT_NE(nullptr, registry->find(tool)) << tool;
        EXPECT_STREQ("", McpToolRegistry::validate(*registry->find(tool), tree).c_str()) << tool;
        return registry->find(tool)->callSafely(tree);
    }
    JsonNode run(const char *tool, const char *arguments = "{}")
    {
        const McpToolResult result = call(tool, arguments);
        EXPECT_FALSE(result.isError()) << tool << ": " << JsonWriter::toString(result.getContent()).c_str();
        return result.getStructuredContent();
    }
    java::String fail(const char *tool, const char *arguments = "{}")
    {
        const McpToolResult result = call(tool, arguments);
        EXPECT_TRUE(result.isError()) << tool;
        return result.getStructuredContent().path("code").asText();
    }
    java::String drawing()
    {
        return JsonWriter::toString(SketchpadPersistence::writeDocument(workspace->getUserSession().getDocument()));
    }

    // Example 3 of the plan: a careless quadrilateral made a square
    void drawSquare()
    {
        run("line_create", "{\"start\":[0,0],\"end\":[2.1,0.1]}");
        run("line_create", "{\"start\":2,\"end\":[1.9,2.2]}");
        run("line_create", "{\"start\":4,\"end\":[-0.1,1.8]}");
        run("line_create", "{\"start\":6,\"end\":1}");
        run("constraint_create", "{\"type\":\"length_ratio\",\"variables\":[1,2,2,4]}");
        run("constraint_create", "{\"type\":\"M\",\"variables\":[2,4,4,6]}");
        run("constraint_create", "{\"type\":\"M\",\"variables\":[4,6,6,1]}");
        run("constraint_create", "{\"type\":\"P\",\"variables\":[1,2,2,4]}");
    }
};

TEST_F(SketchpadAutomationTest, given_agent_when_squareIsDrawnSavedAndLoaded_then_idsAndResidualsAreTheSame)
{
    // 1. Arrange
    drawSquare();
    const JsonNode solved = run("solve");
    EXPECT_STREQ("satisfied", solved.path("solve").path("status").asText().c_str());
    const java::String before = drawing();

    // Action
    run("scene_save", "{\"name\":\"square\",\"title\":\"A square\"}");
    run("line_create", "{\"start\":[3,3],\"end\":[3,2]}");
    EXPECT_STREQ("unsaved_changes", fail("scene_load", "{\"name\":\"square\"}").c_str());
    run("scene_load", "{\"name\":\"square\",\"discard_changes\":true}");

    // Assert
    EXPECT_STREQ(before.c_str(), drawing().c_str());
    EXPECT_LE(run("solve").path("solve").path("maximum_residual").asDouble(), 1e-9);
    EXPECT_STREQ(before.c_str(), drawing().c_str());
}

TEST_F(SketchpadAutomationTest, given_demoOfThreeScenes_when_controlled_then_thePreviousDrawingIsIntact)
{
    // 1. Arrange
    drawSquare();
    run("scene_save", "{\"name\":\"a\"}");
    run("picture_create", "{\"name\":\"empty\"}");
    run("scene_save", "{\"name\":\"b\",\"script\":[{\"page\":[0,0],\"button\":\"draw\",\"ms\":400,\"caption\":\"a "
        "line\"},{\"page\":[2,1],\"button\":\"stop\",\"ms\":1000},{\"command\":\"text_create\",\"arguments\":"
        "{\"text\":\"HELLO\",\"x\":0,\"y\":-1}}]}");
    run("scene_save", "{\"name\":\"c\"}");
    run("demo_save", "{\"name\":\"tour\",\"title\":\"Tour\",\"scenes\":[{\"scene\":\"a\",\"seconds\":2},"
        "{\"scene\":\"b\",\"seconds\":1},{\"scene\":\"c\",\"seconds\":1}]}");
    const java::String before = drawing();
    workspace->setTime(1000);

    // Action and assert
    run("demo_start", "{\"name\":\"tour\"}");
    EXPECT_STREQ("not_in_this_mode", fail("line_create", "{\"start\":[0,0],\"end\":[1,1]}").c_str());
    workspace->setTime(2000);
    EXPECT_EQ(1000, run("demo_status").path("remaining_ms").asDouble());
    run("demo_pause");
    workspace->setTime(9000);
    EXPECT_EQ(0, run("demo_status").path("scene_index").asInt());
    run("demo_next");
    run("demo_resume");
    run("demo_set_speed", "{\"speed\":2}");
    workspace->setTime(9000 + 0.5 * 1900 + 1);
    JsonNode status = run("demo_status");
    EXPECT_EQ(3, status.path("step").asInt());
    EXPECT_STREQ("a line", status.path("caption").asText().c_str());
    EXPECT_TRUE(status.path("problem").isMissingNode()) << status.path("problem").asText().c_str();
    EXPECT_EQ(5, run("picture_get").path("entities").size() + 1);
    EXPECT_GT(run("view_capture", "{\"format\":\"strokes\"}").path("stroke_count").asInt(), 5);
    run("demo_go_to", "{\"scene\":\"a\"}");
    EXPECT_EQ(0, run("demo_status").path("scene_index").asInt());
    EXPECT_STREQ("not_found", fail("demo_go_to", "{\"scene\":7}").c_str());
    run("demo_stop");
    EXPECT_STREQ("stopped", run("demo_status").path("state").asText().c_str());
    EXPECT_STREQ(before.c_str(), drawing().c_str());
}

TEST_F(SketchpadAutomationTest, given_scriptedScene_when_playedAtOtherSpeedAndRhythm_then_theDrawingIsTheSame)
{
    // 1. Arrange: a triangle that is made equilateral while a corner moves
    run("line_create", "{\"start\":[0,0],\"end\":[2,0]}");
    run("line_create", "{\"start\":2,\"end\":[1,1]}");
    run("line_create", "{\"start\":4,\"end\":1}");
    run("constraint_create", "{\"type\":\"M\",\"variables\":[1,2,2,4]}");
    run("constraint_create", "{\"type\":\"M\",\"variables\":[2,4,4,1]}");
    run("scene_save", "{\"name\":\"s\",\"script\":[{\"page\":[2,0],\"button\":\"move\"},{\"page\":[3,1],"
        "\"button\":\"stop\",\"ms\":1500}]}");
    run("demo_save", "{\"name\":\"d\",\"scenes\":[{\"scene\":\"s\",\"seconds\":1000}]}");
    java::String results[2];

    // Action
    for ( int i = 0; i < 2; i++ ) {
        workspace->setTime(0);
        run("demo_start", "{\"name\":\"d\"}");
        if ( i == 1 ) {
            run("demo_set_speed", "{\"speed\":7}");
        }
        for ( int t = 0; t <= 3000; t += i == 0 ? 7 : 131 ) {
            workspace->setTime(t);
        }
        EXPECT_EQ(2, run("demo_status").path("step").asInt());
        results[i] = JsonWriter::toString(run("picture_get"));
        run("demo_stop");
        workspace->getPlayer().stop();
    }

    // Assert
    EXPECT_STREQ(results[0].c_str(), results[1].c_str());
}

TEST_F(SketchpadAutomationTest, given_demo_when_itsTimeEnds_then_itStops)
{
    run("scene_save", "{\"name\":\"a\"}");
    run("demo_save", "{\"name\":\"d\",\"scenes\":[{\"scene\":\"a\",\"seconds\":1},{\"scene\":\"a\",\"seconds\":1}]}");
    run("demo_start", "{\"name\":\"d\"}");
    workspace->setTime(1999);
    EXPECT_STREQ("playing", run("demo_status").path("state").asText().c_str());
    workspace->setTime(2001);
    EXPECT_STREQ("stopped", run("demo_status").path("state").asText().c_str());
}

TEST_F(SketchpadAutomationTest, given_namesThatLeaveTheFolder_when_used_then_areRejected)
{
    EXPECT_STREQ("invalid_argument", fail("scene_save", "{\"name\":\"../evil\"}").c_str());
    EXPECT_STREQ("invalid_argument", fail("scene_save", "{\"name\":\"a/b\"}").c_str());
    EXPECT_STREQ("invalid_argument", fail("scene_load", "{\"name\":\"..\",\"discard_changes\":true}").c_str());
    EXPECT_STREQ("invalid_argument", fail("scene_delete", "{\"name\":\"\"}").c_str());
    EXPECT_STREQ("not_found", fail("demo_start", "{\"name\":\"none\"}").c_str());
    EXPECT_EQ(0, run("scene_list").path("scenes").size());
    run("scene_save", "{\"name\":\"a\"}");
    EXPECT_STREQ("already_exists", fail("scene_save", "{\"name\":\"a\"}").c_str());
    run("scene_save", "{\"name\":\"a\",\"replace\":true}");
    run("scene_delete", "{\"name\":\"a\"}");
    EXPECT_EQ(0, run("scene_list").path("scenes").size());
}

TEST_F(SketchpadAutomationTest, given_everyTool_when_describedAndMisused_then_hasATypedError)
{
    EXPECT_EQ(SketchpadCommandInterpreter::getCommandCount(), registry->size());
    EXPECT_STREQ("unknown_entity", fail("entity_get", "{\"id\":99}").c_str());
    EXPECT_STREQ("unknown_entity", fail("entity_move", "{\"id\":99,\"x\":0,\"y\":0}").c_str());
    EXPECT_STREQ("unknown_entity", fail("entity_resize", "{\"id\":99}").c_str());
    EXPECT_STREQ("unknown_entity", fail("entity_delete", "{\"id\":99}").c_str());
    EXPECT_STREQ("unknown_entity", fail("entity_fix", "{\"id\":99}").c_str());
    EXPECT_STREQ("unknown_entity", fail("entity_show", "{\"id\":99,\"visibility\":\"hidden\"}").c_str());
    EXPECT_STREQ("unknown_entity", fail("entity_merge", "{\"a\":99,\"b\":98}").c_str());
    EXPECT_STREQ("unknown_entity", fail("scalar_set", "{\"id\":99,\"value\":1}").c_str());
    EXPECT_STREQ("unknown_entity", fail("line_create", "{\"start\":99,\"end\":[0,0]}").c_str());
    EXPECT_STREQ("invalid_argument", fail("line_create", "{\"start\":\"x\",\"end\":[0,0]}").c_str());
    EXPECT_STREQ("invalid_argument", fail("text_create", "{\"text\":\"\",\"x\":0,\"y\":0}").c_str());
    EXPECT_STREQ("unknown_picture", fail("picture_get", "{\"picture\":\"x\"}").c_str());
    EXPECT_STREQ("unknown_picture", fail("picture_select", "{\"picture\":5}").c_str());
    EXPECT_STREQ("unknown_picture", fail("instance_create", "{\"master\":\"x\",\"x\":0,\"y\":0}").c_str());
    EXPECT_STREQ("unknown_picture", fail("definition_copy", "{\"definition\":\"x\"}").c_str());
    EXPECT_STREQ("unknown_entity", fail("instance_dismember", "{\"id\":99}").c_str());
    EXPECT_STREQ("invalid_argument", fail("constraint_create", "{\"type\":\"zz\",\"variables\":[]}").c_str());
    EXPECT_STREQ("invalid_argument", fail("constraint_create", "{\"type\":\"L\",\"variables\":[1]}").c_str());
    EXPECT_STREQ("not_found", fail("undo").c_str());
    EXPECT_STREQ("not_found", fail("demo_pause").c_str());
    EXPECT_STREQ("invalid_argument", fail("pen_script", "{\"steps\":[{\"button\":\"zz\"}]}").c_str());
    EXPECT_EQ(25, run("constraint_types").path("types").size());
    run("mode_set", "{\"mode\":\"historical-1963\"}");
    EXPECT_STREQ("not_in_this_mode", fail("picture_create", "{\"name\":\"x\",\"three_dimensional\":true}").c_str());
}

TEST_F(SketchpadAutomationTest, given_penScriptAndTools_when_theSameIsDrawn_then_theModelsAreEqual)
{
    // 1. Arrange: an L, with the corner shared
    run("pen_script", "{\"steps\":[{\"page\":[0,0],\"button\":\"draw\"},{\"page\":[2,0],\"button\":\"draw\"},"
        "{\"page\":[2,1.5],\"button\":\"stop\"}]}");
    const java::String withPen = JsonWriter::toString(run("picture_get"));
    run("picture_create", "{\"name\":\"other\"}");

    // Action
    SketchpadWorkspace second(SketchpadSceneLibrary("", ""));
    SketchpadCommandInterpreter interpreter(nullptr, &second);
    jackson::databind::ObjectMapper mapper;
    JsonNode data;
    EXPECT_TRUE(interpreter.execute("line_create", mapper.readTree("{\"start\":[0,0],\"end\":[2,0]}"), data).isOk());
    EXPECT_TRUE(interpreter.execute("line_create", mapper.readTree("{\"start\":2,\"end\":[2,1.5]}"), data).isOk());
    EXPECT_TRUE(interpreter.execute("picture_get", mapper.readTree("{}"), data).isOk());

    // Assert
    EXPECT_STREQ(withPen.c_str(), JsonWriter::toString(data).c_str());
}

TEST_F(SketchpadAutomationTest, given_drawing_when_captured_then_thePngIsMade)
{
    drawSquare();
    run("text_create", "{\"text\":\"AN 8 SIDED? $ 0123456789 QXZ\",\"x\":0,\"y\":3,\"size\":0.25}");
    run("number_create", "{\"value\":-1.25,\"x\":0,\"y\":-2}");
    run("display_options_set", "{\"constraints\":true}");

    const McpToolResult result = call("view_capture", "{\"size\":700}");

    EXPECT_FALSE(result.isError());
    EXPECT_STREQ("image", result.getContent().path(1L).path("type").asText().c_str());
    if ( getenv("SKETCHPAD_CAPTURE_FILE") != nullptr ) {
        java::FileOutputStream file(getenv("SKETCHPAD_CAPTURE_FILE"));
        SketchpadCaptureImage::writePng(workspace->getUserSession().getDisplayFile(), 700, file);
    }
}

TEST_F(SketchpadAutomationTest, given_wrongDrawings_when_read_then_theModelIsNotTouched)
{
    // 1. Arrange
    drawSquare();
    const java::String good = drawing();
    const char *changes[][2] = {
        {"\"version\":1", "\"version\":9"}, {"\"kind\":\"line\"", "\"kind\":\"arc\""},
        {"\"kind\":\"point\"", "\"kind\":\"text\""}, {"\"references\":[1,2]", "\"references\":[1,77]"},
        {"\"references\":[1,2]", "\"references\":[1,3]"}, {"\"id\":2", "\"id\":1"},
        {"\"attachers\":[]", "\"attachers\":[40]"}, {"length_ratio", "unknown"},
        {"\"nextId\":", "\"nextId\":99999"}
    };

    // Action
    for ( const char *const(&change)[2] : changes ) {
        std::string text = good.c_str();
        const size_t at = text.find(change[0]);
        ASSERT_NE(std::string::npos, at) << change[0];
        text.replace(at, strlen(change[0]), change[1]);
        jackson::databind::ObjectMapper mapper;
        SketchpadDocument document;
        const SketchpadResult result = SketchpadPersistence::readDocument(mapper.readTree(text.c_str()), document);

        // Assert
        EXPECT_FALSE(result.isOk()) << change[1];
        EXPECT_EQ(0, document.getModel().getPicture(1)->getEntities().size());
    }
}
