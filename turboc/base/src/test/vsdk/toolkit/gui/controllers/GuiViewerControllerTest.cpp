#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/controllers/GuiViewerController.h"

// Port of java/base/src/test/vsdk/toolkit/gui/controllers/GuiViewerControllerTest.java:
// the default commands of a viewer controller do nothing, and a viewer
// overrides only the ones it understands.

class IgnoringViewer : public GuiViewerController {
};

class RecordingViewer : public GuiViewerController {
private:
    ArrayList<String> calls;

public:
    RecordingViewer(): calls() {}

    virtual void selectElement(const String &elementName, const String &type)
    {
        calls.add(String("select ") + elementName + " " + type);
    }

    const ArrayList<String> &getCalls() const
    {
        return calls;
    }
};

TEST(GuiViewerControllerTest, given_aViewerThatOverridesNothing_when_commandsArrive_then_theyAreIgnored)
{
    // 1. Arrange
    IgnoringViewer viewer;
    GuiViewerController *controller = &viewer;

    // Action
    controller->selectElement(String("md2.glCommands.glCommand[5]"), String("Md2GlCommand"));
    controller->unselectAllElements();

    // Assert
    EXPECT_TRUE(GuiViewerController::CLASS.isAssignableFrom(controller->getClass()));
}

TEST(GuiViewerControllerTest, given_aViewerThatOverridesSelect_when_commandsArrive_then_onlySelectIsHandled)
{
    // 1. Arrange
    RecordingViewer viewer;
    GuiViewerController *controller = &viewer;

    // Action
    controller->selectElement(String("md2.triangles.triangle[66]"), String("int[][]"));
    controller->unselectAllElements();

    // Assert
    ASSERT_EQ(1L, viewer.getCalls().size());
    EXPECT_STREQ("select md2.triangles.triangle[66] int[][]", viewer.getCalls().get(0).c_str());
}

VITRAL_TEST_MAIN()
