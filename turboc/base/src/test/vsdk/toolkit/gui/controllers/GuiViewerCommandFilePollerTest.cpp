#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandFilePoller.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "vsdk/toolkit/gui/controllers/RecordingGuiViewer.h"
#include "vsdk/toolkit/io/PersistenceElement.h"

// Port of java/base/src/test/vsdk/toolkit/gui/controllers/GuiViewerCommandFilePollerTest.java:
// the commands a host appends to an NDJSON file. The files have 8.3 names,
// in the folder of the temporary files.

static void
append(const String &path, const String &text)
{
    FILE *out = fopen(path.c_str(), "ab");

    if ( out != NULL ) {
        fwrite(text.c_str(), 1, (size_t)text.length(), out);
        fclose(out);
    }
}

TEST(GuiViewerCommandFilePollerTest, given_completeLines_when_polled_then_theirCommandsArePushedInOrder)
{
    // 1. Arrange
    const String path = vitralTestTempDir() + "gvcmdfa.ndj";
    GuiViewerCommandQueue queue;
    RecordingGuiViewer viewer;
    GuiViewerCommandFilePoller poller(path);
    int beforeTheFile;
    int pushed;
    remove(path.c_str());
    beforeTheFile = poller.poll(&queue);
    append(path, GuiViewerCommand::selectElement(String("md2.triangles.triangle[66]"),
                                                 String("int[][]")).toJson() + "\n" +
                 "not a command\n" + GuiViewerCommand::unselectAllElements().toJson() + "\n");

    // Action
    pushed = poller.poll(&queue);
    remove(path.c_str());

    // Assert
    EXPECT_EQ(0, beforeTheFile);
    EXPECT_EQ(2, pushed);
    EXPECT_EQ(PERSISTENCE_OK, poller.getLastStatus());
    EXPECT_EQ(2, queue.applyPending(&viewer));
    ASSERT_EQ(2L, viewer.getCalls().size());
    EXPECT_STREQ("select md2.triangles.triangle[66] int[][]", viewer.getCalls().get(0).c_str());
    EXPECT_STREQ("unselect", viewer.getCalls().get(1).c_str());
}

TEST(GuiViewerCommandFilePollerTest, given_aPartialLastLine_when_polled_then_itWaitsForTheNextPoll)
{
    // 1. Arrange
    const String path = vitralTestTempDir() + "gvcmdfb.ndj";
    const String line = GuiViewerCommand::selectElement(String("md2.glCommands[5]"),
                                                        String("Md2GlCommand")).toJson();
    GuiViewerCommandQueue queue;
    RecordingGuiViewer viewer;
    GuiViewerCommandFilePoller poller(path);
    int first;
    int second;
    remove(path.c_str());
    append(path, GuiViewerCommand::unselectAllElements().toJson() + "\n" + line.substring(0, 20));

    // Action
    first = poller.poll(&queue);
    append(path, line.substring(20) + "\n");
    second = poller.poll(&queue);
    remove(path.c_str());

    // Assert
    EXPECT_EQ(1, first);
    EXPECT_EQ(1, second);
    EXPECT_EQ(2, queue.applyPending(&viewer));
    ASSERT_EQ(2L, viewer.getCalls().size());
    EXPECT_STREQ("unselect", viewer.getCalls().get(0).c_str());
    EXPECT_STREQ("select md2.glCommands[5] Md2GlCommand", viewer.getCalls().get(1).c_str());
}

VITRAL_TEST_MAIN()
