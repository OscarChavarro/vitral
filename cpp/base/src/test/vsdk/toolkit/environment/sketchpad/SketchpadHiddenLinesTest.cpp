#include <cmath>
#include <cstdio>

#include <gtest/gtest.h>

#include "jackson/databind/ObjectMapper.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadCommandInterpreter.h"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadWorkspace.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadPersistence.h"
#include "vsdk/toolkit/environment/sketchpad/shell/SketchpadShell.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"

using jackson::databind::JsonNode;

/** A workspace with a picture in space, and its commands as JSON */
class SketchpadHiddenLinesTest : public testing::Test {
  protected:
    static JsonNode run(SketchpadWorkspace &workspace, const char *name, const char *arguments = "{}")
    {
        jackson::databind::ObjectMapper mapper;
        JsonNode data = JsonNode::newObject();
        const SketchpadResult result =
            SketchpadCommandInterpreter(&workspace.getUserSession(), &workspace).execute(name, mapper.readTree(arguments), data);
        EXPECT_TRUE(result.isOk()) << name << ": " << result.getMessage().c_str();
        data.put("result_id", JsonNode::newIntegralNumber(result.getId()));
        return data;
    }
    static void begin(SketchpadWorkspace &workspace)
    {
        run(workspace, "picture_create", "{\"name\":\"blocks\",\"three_dimensional\":true}");
    }
    static int count(SketchpadWorkspace &workspace, int view, bool hidden)
    {
        const java::ArrayList<SketchpadStroke> &strokes =
            workspace.getVisibleSession().getDisplayFile().getStrokes();
        int found = 0;
        for ( long i = 0; i < strokes.size(); i++ ) {
            const SketchpadStroke &stroke = strokes.get(i);
            const bool isLine = std::fabs(stroke.getStartX() - stroke.getEndX()) +
                std::fabs(stroke.getStartY() - stroke.getEndY()) > 1e-6 && stroke.getEntityId() != 0;
            found += isLine && stroke.getView() == view &&
                (stroke.getStrokeClass() == SketchpadStrokeClass::HIDDEN) == hidden ? 1 : 0;
        }
        return found;
    }
};

typedef SketchpadView3 V;

TEST_F(SketchpadHiddenLinesTest, given_box_when_presentationChanges_then_backEdgesAreHiddenAndModelIsTheSame)
{
    // 1. Arrange
    SketchpadWorkspace workspace(SketchpadSceneLibrary("", ""));
    begin(workspace);
    run(workspace, "solid_create", "{\"shape\":\"box\",\"base\":[0,0,0],\"width\":2}");
    const java::String before =
        JsonWriter::toString(SketchpadPersistence::writeModel(workspace.getUserSession().getDocument().getModel()));
    EXPECT_EQ(12, count(workspace, V::PERSPECTIVE, false));

    // Action and assert: three edges are behind
    run(workspace, "view3_set", "{\"view\":\"perspective\",\"presentation\":\"visible_lines\"}");
    EXPECT_EQ(9, count(workspace, V::PERSPECTIVE, false));
    EXPECT_EQ(0, count(workspace, V::PERSPECTIVE, true));
    run(workspace, "view3_set", "{\"view\":\"perspective\",\"presentation\":\"dashed_hidden\"}");
    // Not divided in dashes
    SketchpadDisplayOptions options = workspace.getUserSession().getDocument().getDisplayOptions();
    options.setDashedByDevice(true);
    workspace.getUserSession().getDocument().setDisplayOptions(options);
    EXPECT_EQ(9, count(workspace, V::PERSPECTIVE, false));
    EXPECT_EQ(3, count(workspace, V::PERSPECTIVE, true));
    EXPECT_STREQ(before.c_str(), JsonWriter::toString(SketchpadPersistence::writeModel(
        workspace.getUserSession().getDocument().getModel())).c_str());
}

TEST_F(SketchpadHiddenLinesTest, given_instanceAndLooseLine_when_shown_then_bothAreInTheView)
{
    // 1. Arrange: a master with a box, two instances, and a line of no solid
    SketchpadWorkspace workspace(SketchpadSceneLibrary("", ""));
    begin(workspace);
    run(workspace, "solid_create", "{\"shape\":\"box\",\"base\":[0,0,0],\"width\":1}");
    run(workspace, "picture_create", "{\"name\":\"yard\",\"three_dimensional\":true}");
    run(workspace, "instance3_create", "{\"master\":\"blocks\",\"position\":[-1.5,0,0]}");
    run(workspace, "instance3_create", "{\"master\":\"blocks\",\"position\":[1.5,0,0]}");
    run(workspace, "line3_create", "{\"start\":[-2,-2,0],\"end\":[2,-2,0]}");

    // Action
    run(workspace, "view3_set", "{\"view\":\"perspective\",\"presentation\":\"visible_lines\",\"all\":true}");

    // Assert
    EXPECT_EQ(9 + 9 + 1, count(workspace, V::PERSPECTIVE, false));
}

TEST_F(SketchpadHiddenLinesTest, given_twoBoxes_when_subtracted_then_oneSolidRemainsAndUndoGivesThemBack)
{
    // 1. Arrange
    SketchpadWorkspace workspace(SketchpadSceneLibrary("", ""));
    begin(workspace);
    const int a = run(workspace, "solid_create", "{\"shape\":\"box\",\"base\":[0,0,0],\"width\":2}")
        .path("result_id").asInt();
    const int b = run(workspace, "solid_create", "{\"shape\":\"box\",\"base\":[1,1,1],\"width\":2}")
        .path("result_id").asInt();
    SketchpadDocument &document = workspace.getUserSession().getDocument();
    const java::String before = JsonWriter::toString(SketchpadPersistence::writeModel(document.getModel()));
    char arguments[100];
    snprintf(arguments, sizeof(arguments), "{\"a\":%d,\"b\":%d,\"operation\":\"difference\"}", a, b);

    // Action
    run(workspace, "solid_combine", arguments);

    // Assert: a cube without a corner has 9 faces, 14 points and 21 edges
    const int picture = document.getCurrentPictureId();
    EXPECT_EQ(1, document.getModel().getEntities(picture, SketchpadEntityKind::SOLID3).size());
    EXPECT_EQ(9, document.getModel().getEntities(picture, SketchpadEntityKind::FACE3).size());
    EXPECT_EQ(14, document.getModel().getEntities(picture, SketchpadEntityKind::POINT3).size());
    EXPECT_EQ(21, document.getModel().getEntities(picture, SketchpadEntityKind::LINE3).size());
    const JsonNode checked = run(workspace, "solid_check");
    EXPECT_TRUE(checked.path("solids").path(0L).path("right").asBoolean());
    run(workspace, "undo");
    EXPECT_STREQ(before.c_str(), JsonWriter::toString(SketchpadPersistence::writeModel(document.getModel())).c_str());
}

TEST_F(SketchpadHiddenLinesTest, given_threads_when_viewTurns_then_lastPictureIsThatOfTheSerialOne)
{
    // 1. Arrange
    SketchpadWorkspace serial(SketchpadSceneLibrary("", ""));
    SketchpadWorkspace parallel(SketchpadSceneLibrary("", ""), true);
    SketchpadWorkspace *const both[] = {&serial, &parallel};
    for ( SketchpadWorkspace *workspace : both ) {
        begin(*workspace);
        run(*workspace, "solid_create", "{\"shape\":\"house\",\"base\":[0,0,0],\"width\":2,\"height\":2}");
        run(*workspace, "solid_create", "{\"shape\":\"box\",\"base\":[1.5,-1.5,0],\"width\":1}");
        run(*workspace, "view3_set", "{\"view\":\"perspective\",\"presentation\":\"visible_lines\"}");
    }

    // Action: the view does not wait for the lines
    for ( int i = 0; i < 40; i++ ) {
        for ( SketchpadWorkspace *workspace : both ) {
            workspace->getUserSession().turnView(0.02, 0.005);
            workspace->updateVisibility();
            EXPECT_GT(workspace->getUserSession().getDisplayFile().getStrokes().size(), 0);
        }
    }
    for ( int i = 0; i < 1000000 && parallel.getVisibility().isBusy(); i++ ) {
        parallel.updateVisibility();
        parallel.getUserSession().getDisplayFile();
    }
    parallel.updateVisibility();

    // Assert
    EXPECT_FALSE(parallel.getVisibility().isBusy());
    const java::ArrayList<SketchpadStroke> &expected = serial.getUserSession().getDisplayFile().getStrokes();
    const java::ArrayList<SketchpadStroke> &actual = parallel.getUserSession().getDisplayFile().getStrokes();
    ASSERT_EQ(expected.size(), actual.size());
    for ( long i = 0; i < expected.size(); i++ ) {
        EXPECT_TRUE(expected.get(i) == actual.get(i)) << i;
    }
}

TEST_F(SketchpadHiddenLinesTest, given_keys_when_solidIsMadeInTheShell_then_itIsInTheDrawing)
{
    // 1. Arrange
    SketchpadWorkspace workspace(SketchpadSceneLibrary("", ""));
    SketchpadShell shell(workspace, "");

    // Action: a new picture in space, a box, and its validation
    shell.pressKey('O');
    shell.movePointer(-0.5, 0.5);
    shell.pressKey('J');
    shell.pressKey('?');

    // Assert
    const SketchpadDocument &document = workspace.getUserSession().getDocument();
    EXPECT_EQ(1, document.getModel().getEntities(document.getCurrentPictureId(), SketchpadEntityKind::SOLID3).size());
    EXPECT_STREQ("1 solids are right", workspace.getUserSession().getMessage().c_str());
}
