#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/RecordingGuiViewer.h"

// Port of java/base/src/test/vsdk/toolkit/gui/controllers/GuiViewerCommandTest.java:
// the NDJSON lines of the commands of a host to a viewer, shared by every
// port of Vitral.

TEST(GuiViewerCommandTest, given_aSelectCommand_when_writtenAndRead_then_itIsTheSameCommand)
{
    // 1. Arrange
    GuiViewerCommand command = GuiViewerCommand::selectElement(
        String("md2.triangles.triangle[66]"), String("int[][]"));

    // Action
    String line = command.toJson();
    GuiViewerCommand *read = GuiViewerCommand::fromJson(line);

    // Assert
    EXPECT_STREQ("{\"command\":\"selectElement\","
                 "\"elementName\":\"md2.triangles.triangle[66]\","
                 "\"type\":\"int[][]\"}", line.c_str());
    ASSERT_TRUE(read != NULL);
    EXPECT_TRUE(read->equals(command));
    EXPECT_STREQ(GuiViewerCommand::SELECT_ELEMENT, read->getCommand().c_str());
    EXPECT_STREQ("md2.triangles.triangle[66]", read->getElementName().c_str());
    EXPECT_STREQ("int[][]", read->getType().c_str());
    delete read;
}

TEST(GuiViewerCommandTest, given_anUnselectCommand_when_writtenAndRead_then_itIsTheSameCommand)
{
    // 1. Arrange
    GuiViewerCommand command = GuiViewerCommand::unselectAllElements();

    // Action
    String line = command.toJson();
    GuiViewerCommand *read = GuiViewerCommand::fromJson(line);

    // Assert
    EXPECT_STREQ("{\"command\":\"unselectAllElements\"}", line.c_str());
    ASSERT_TRUE(read != NULL);
    EXPECT_TRUE(read->equals(command));
    EXPECT_STREQ(GuiViewerCommand::UNSELECT_ALL_ELEMENTS, read->getCommand().c_str());
    // Java gives null for both
    EXPECT_TRUE(read->getElementName().isEmpty());
    EXPECT_TRUE(read->getType().isEmpty());
    delete read;
}

TEST(GuiViewerCommandTest, given_malformedLines_when_read_then_theyGiveNull)
{
    // 1. Arrange
    static const char *const lines[] = {
        "",
        "not json",
        "[\"selectElement\"]",
        "{\"command\":\"selectElement\"",
        "{\"elementName\":\"md2\",\"type\":\"Md2Mesh\"}",
        "{\"command\":\"zoom\"}",
        "{\"command\":5}",
        "{\"command\":\"selectElement\",\"type\":\"int[][]\"}",
        "{\"command\":\"selectElement\",\"elementName\":\"md2\"}",
        "{\"command\":\"selectElement\",\"elementName\":7,\"type\":\"x\"}"
    };
    int i;

    for ( i = 0; i < 10; i++ ) {
        // Action
        GuiViewerCommand *read = GuiViewerCommand::fromJson(String(lines[i]));

        // Assert
        if ( read != NULL ) {
            printf("Read a command from: %s\n", lines[i]);
        }
        EXPECT_TRUE(read == NULL);
        delete read;
    }
}

TEST(GuiViewerCommandTest, given_commands_when_appliedToAController_then_eachCallsItsMethod)
{
    // 1. Arrange
    RecordingGuiViewer viewer;

    // Action
    GuiViewerCommand::selectElement(String("md2.glCommands[3]"), String("Md2GlCommand"))
        .applyTo(&viewer);
    GuiViewerCommand::unselectAllElements().applyTo(&viewer);

    // Assert
    ASSERT_EQ(2L, viewer.getCalls().size());
    EXPECT_STREQ("select md2.glCommands[3] Md2GlCommand", viewer.getCalls().get(0).c_str());
    EXPECT_STREQ("unselect", viewer.getCalls().get(1).c_str());
}

VITRAL_TEST_MAIN()
