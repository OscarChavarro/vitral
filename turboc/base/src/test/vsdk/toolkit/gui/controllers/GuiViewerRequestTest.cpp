#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/controllers/GuiViewerListener.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerRequest.h"

// Port of java/base/src/test/vsdk/toolkit/gui/controllers/GuiViewerRequestTest.java:
// the NDJSON lines of the requests of a viewer to its host, shared by every
// port of Vitral.

/** A listener that counts the requests it receives */
class RecordingGuiViewerListener : public GuiViewerListener {
private:
    int unselectAllElementsRequests;

public:
    RecordingGuiViewerListener(): unselectAllElementsRequests(0) {}

    virtual void unselectAllElementsRequested()
    {
        unselectAllElementsRequests++;
    }

    int getUnselectAllElementsRequests() const
    {
        return unselectAllElementsRequests;
    }
};

TEST(GuiViewerRequestTest, given_anUnselectRequest_when_written_then_itIsItsLine)
{
    // 1. Arrange
    GuiViewerRequest request = GuiViewerRequest::unselectAllElementsRequested();

    // Action
    String line = request.toJson();

    // Assert
    EXPECT_STREQ("{\"request\":\"unselectAllElementsRequested\"}", line.c_str());
    EXPECT_STREQ(GuiViewerRequest::UNSELECT_ALL_ELEMENTS_REQUESTED, request.getRequest().c_str());
}

TEST(GuiViewerRequestTest, given_itsLine_when_read_then_itIsTheSameRequest)
{
    // 1. Arrange
    GuiViewerRequest request = GuiViewerRequest::unselectAllElementsRequested();

    // Action
    GuiViewerRequest *read = GuiViewerRequest::fromJson(request.toJson());
    GuiViewerRequest *readWithLineEnd = GuiViewerRequest::fromJson(request.toJson() + "\n");

    // Assert
    ASSERT_TRUE(read != NULL);
    ASSERT_TRUE(readWithLineEnd != NULL);
    EXPECT_TRUE(read->equals(request));
    EXPECT_TRUE(readWithLineEnd->equals(request));
    EXPECT_STREQ(GuiViewerRequest::UNSELECT_ALL_ELEMENTS_REQUESTED, read->getRequest().c_str());
    delete read;
    delete readWithLineEnd;
}

TEST(GuiViewerRequestTest, given_malformedLines_when_read_then_theyGiveNull)
{
    // 1. Arrange
    static const char *const lines[] = {
        "not json",
        "[1]",
        "{}",
        "{\"request\":5}",
        "{\"request\":\"other\"}"
    };
    int i;

    for ( i = 0; i < 5; i++ ) {
        // Action
        GuiViewerRequest *read = GuiViewerRequest::fromJson(String(lines[i]));

        // Assert
        if ( read != NULL ) {
            printf("Read a request from: %s\n", lines[i]);
        }
        EXPECT_TRUE(read == NULL);
        delete read;
    }
}

TEST(GuiViewerRequestTest, given_aRequest_when_appliedToAListener_then_itCallsItsMethodOnce)
{
    // 1. Arrange
    RecordingGuiViewerListener listener;

    // Action
    GuiViewerRequest::unselectAllElementsRequested().applyTo(&listener);

    // Assert
    EXPECT_EQ(1, listener.getUnselectAllElementsRequests());
}

VITRAL_TEST_MAIN()
