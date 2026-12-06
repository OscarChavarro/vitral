#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "vsdk/toolkit/gui/controllers/RecordingGuiViewer.h"

// Port of java/base/src/test/vsdk/toolkit/gui/controllers/GuiViewerCommandQueueTest.java:
// the commands that wait for the code that draws a viewer.

TEST(GuiViewerCommandQueueTest, given_pushedCommands_when_applied_then_theyRunInOrderOnce)
{
    // 1. Arrange
    GuiViewerCommandQueue queue;
    RecordingGuiViewer viewer;
    queue.push(GuiViewerCommand::selectElement(String("md2.triangles[1]"), String("int[][]")));
    queue.push(GuiViewerCommand::unselectAllElements());
    queue.push(GuiViewerCommand::selectElement(String("md2.glCommands[2]"), String("Md2GlCommand")));

    // Action
    int applied = queue.applyPending(&viewer);
    int appliedAgain = queue.applyPending(&viewer);

    // Assert
    EXPECT_EQ(3, applied);
    EXPECT_EQ(0, appliedAgain);
    EXPECT_TRUE(queue.isEmpty());
    ASSERT_EQ(3L, viewer.getCalls().size());
    EXPECT_STREQ("select md2.triangles[1] int[][]", viewer.getCalls().get(0).c_str());
    EXPECT_STREQ("unselect", viewer.getCalls().get(1).c_str());
    EXPECT_STREQ("select md2.glCommands[2] Md2GlCommand", viewer.getCalls().get(2).c_str());
}

VITRAL_TEST_MAIN()
