#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <string.h>

#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "java/util/Base64.h"

static String encode(const char *text)
{
    return Base64::getEncoder().encodeToString(((const unsigned char *)(text)),
        ((int)(strlen(text))));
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
        bytes[i] = ((unsigned char)(i));
    }

    // Action
    const ArrayList<unsigned char> decoded =
        Base64::getDecoder().decode(Base64::getEncoder().encodeToString(bytes, 256));

    // Assert
    ASSERT_EQ(256, decoded.size());
    for ( int i = 0; i < 256; i++ ) {
        EXPECT_EQ(bytes[i], decoded.get(i));
    }
}

TEST(Base64Test, given_wrongTexts_when_decoded_then_anExceptionIsThrown)
{
    EXPECT_THROW(Base64::getDecoder().decode("Zg="), IllegalArgumentException);
    EXPECT_THROW(Base64::getDecoder().decode("Z"), IllegalArgumentException);
    EXPECT_THROW(Base64::getDecoder().decode("Zm9*"), IllegalArgumentException);
    EXPECT_THROW(Base64::getDecoder().decode("Zg==Zg=="), IllegalArgumentException);
}

VITRAL_TEST_MAIN()
