#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerRequest.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerRequestFileWriter.h"

// Port of java/base/src/test/vsdk/toolkit/gui/controllers/GuiViewerRequestFileWriterTest.java:
// the requests a viewer appends to an NDJSON file for its host. The files
// have 8.3 names, in the folder of the temporary files.

/** The text of a file, empty when it can not be read */
static String readText(const String &path)
{
    String text;
    char block[256];
    size_t count;
    FILE *in = fopen(path.c_str(), "rb");

    if ( in == NULL ) {
        return text;
    }
    while ( (count = fread(block, 1, sizeof(block) - 1, in)) > 0 ) {
        block[count] = '\0';
        text += block;
    }
    fclose(in);
    return text;
}

TEST(GuiViewerRequestFileWriterTest, given_twoRequests_when_written_then_theFileHasTheirLines)
{
    // 1. Arrange
    const String path = vitralTestTempDir() + "gvreqwa.ndj";
    const String line = GuiViewerRequest::unselectAllElementsRequested().toJson();
    GuiViewerRequestFileWriter writer(path);
    String text;
    remove(path.c_str());

    // Action
    writer.unselectAllElementsRequested();
    writer.write(GuiViewerRequest::unselectAllElementsRequested());
    text = readText(path);
    remove(path.c_str());

    // Assert
    EXPECT_STREQ((line + "\n" + line + "\n").c_str(), text.c_str());
    const int end = text.indexOf('\n');
    ASSERT_TRUE(end > 0);
    GuiViewerRequest *first = GuiViewerRequest::fromJson(text.substring(0, end));
    GuiViewerRequest *second = GuiViewerRequest::fromJson(text.substring(end + 1));
    ASSERT_TRUE(first != NULL);
    ASSERT_TRUE(second != NULL);
    EXPECT_TRUE(first->equals(GuiViewerRequest::unselectAllElementsRequested()));
    EXPECT_TRUE(second->equals(GuiViewerRequest::unselectAllElementsRequested()));
    delete first;
    delete second;
}

TEST(GuiViewerRequestFileWriterTest, given_aFolderThatDoesNotExist_when_written_then_itDoesNotFail)
{
    // 1. Arrange
    const String path = vitralTestTempDir() + "nofolder/gvreqwb.ndj";
    GuiViewerRequestFileWriter writer(path);

    // Action
    writer.unselectAllElementsRequested();

    // Assert
    EXPECT_TRUE(readText(path).isEmpty());
}

VITRAL_TEST_MAIN()
