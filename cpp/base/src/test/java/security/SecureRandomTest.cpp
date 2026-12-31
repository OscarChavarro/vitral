#include <cstring>

#include <gtest/gtest.h>
#include "java/security/DigestException.h"
#include "java/security/GeneralSecurityException.h"
#include "java/security/NoSuchAlgorithmException.h"
#include "java/security/SecureRandom.h"

TEST(SecureRandomTest, given_anArray_when_nextBytes_then_onlyItsBytesChange)
{
    // Arrange
    unsigned char first[66] = {0};
    unsigned char second[66] = {0};
    java::SecureRandom random;

    // Action
    random.nextBytes(first + 1, 64);
    random.nextBytes(second + 1, 64);

    // Assert: 64 equal bytes do not happen
    EXPECT_NE(0, std::memcmp(first, second, sizeof(first)));
    EXPECT_EQ(0, first[0]);
    EXPECT_EQ(0, first[65]);

    // Action
    std::memcpy(second, first, sizeof(first));
    random.nextBytes(first, 0);

    // Assert
    EXPECT_EQ(0, std::memcmp(first, second, sizeof(first)));
}

TEST(SecurityExceptionsTest, given_exceptions_when_caughtByTheirSuperclass_then_theirMessage)
{
    try {
        throw java::NoSuchAlgorithmException("MD0");
    }
    catch ( const java::GeneralSecurityException &problem ) {
        EXPECT_STREQ("MD0", problem.getMessage().c_str());
    }
    EXPECT_THROW(throw java::NoSuchAlgorithmException(), java::GeneralSecurityException);
    EXPECT_THROW(throw java::DigestException(), java::GeneralSecurityException);
    EXPECT_THROW(throw java::GeneralSecurityException(), java::Exception);
    EXPECT_STREQ("", java::DigestException().getMessage().c_str());
}
