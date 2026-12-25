#include <gtest/gtest.h>
#include "java/lang/RuntimeException.h"
#include "vsdk/toolkit/common/VSDKException.h"

/**
Port of Java's `VSDKExceptionTest`, without the causes: `java::Exception` has
none.
*/

namespace {

class SampleException : public VSDKException {
  public:
    SampleException() : VSDKException() {}
    explicit SampleException(const java::String &message) : VSDKException(message) {}
};

}

TEST(VSDKExceptionTest, given_message_when_constructed_then_itFollowsTheJavaExceptionContract) {
    // Action
    const SampleException empty;
    const SampleException withMessage("can not write");
    const java::Exception *general = &withMessage;

    // Assert
    EXPECT_STREQ(java::String(empty.getMessage()).c_str(), "");
    EXPECT_STREQ(java::String(withMessage.getMessage()).c_str(), "can not write");
    EXPECT_EQ(dynamic_cast<const java::RuntimeException *>(general), nullptr);
}
