#include <cstring>

#include <gtest/gtest.h>

#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "java/util/Base64.h"

namespace {

java::String encode(const char *text)
{
    return java::Base64::getEncoder().encodeToString(reinterpret_cast<const unsigned char *>(text),
        static_cast<int>(std::strlen(text)));
}

}

/// The examples of RFC 4648
TEST(Base64Test, given_theTextsOfTheRfc_when_encoded_then_theyHaveTheirPadding)
{
    EXPECT_STREQ("", encode("").c_str());
    EXPECT_STREQ("Zg==", encode("f").c_str());
    EXPECT_STREQ("Zm8=", encode("fo").c_str());
    EXPECT_STREQ("Zm9v", encode("foo").c_str());
    EXPECT_STREQ("Zm9vYmFy", encode("foobar").c_str());
}

TEST(Base64Test, given_allTheBytes_when_encodedAndDecoded_then_theyAreTheSame)
{
    // 1. Arrange
    unsigned char bytes[256];
    for ( int i = 0; i < 256; i++ ) {
        bytes[i] = static_cast<unsigned char>(i);
    }

    // Action
    const java::ArrayList<unsigned char> decoded =
        java::Base64::getDecoder().decode(java::Base64::getEncoder().encodeToString(bytes, 256));

    // Assert
    ASSERT_EQ(256, decoded.size());
    for ( int i = 0; i < 256; i++ ) {
        EXPECT_EQ(bytes[i], decoded.get(i));
    }
}

TEST(Base64Test, given_wrongTexts_when_decoded_then_anExceptionIsThrown)
{
    EXPECT_THROW(java::Base64::getDecoder().decode("Zg="), java::IllegalArgumentException);
    EXPECT_THROW(java::Base64::getDecoder().decode("Z"), java::IllegalArgumentException);
    EXPECT_THROW(java::Base64::getDecoder().decode("Zm9*"), java::IllegalArgumentException);
    EXPECT_THROW(java::Base64::getDecoder().decode("Zg==Zg=="), java::IllegalArgumentException);
}
