#include "vsdk/toolkit/VitralTest.h"
#include "java/io/File.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBAImageHDRUncompressed.h"

// The tests of the C++ port for the files that need the library of OpenEXR are
// not here, as this port does not have it.

TEST(ImagePersistenceExrTest, given_filesThatAreNotExr_when_imported_then_thereIsNoImage)
{
    // 1. Arrange
    const String path = vitralTestTempDir() + "ipwrong.exr";
    FILE *fd = fopen(path.c_str(), "wb");
    ASSERT_TRUE(fd != NULL);
    fputs("This is not a picture", fd);
    fclose(fd);

    // Action
    /// OWN: deleted at the end of the test.
    RGBAImageHDRUncompressed *wrong = ImagePersistence::importRGBAHDR(File(path.c_str()));
    /// OWN: deleted at the end of the test.
    RGBAImageHDRUncompressed *missing = ImagePersistence::importRGBAHDR(File("ipmissin.exr"));
    /// OWN: deleted at the end of the test.
    RGBAImageHDRUncompressed *other = ImagePersistence::importRGBAHDR(File("ipother.png"));

    // Assert
    EXPECT_TRUE(wrong == NULL);
    EXPECT_TRUE(missing == NULL);
    EXPECT_TRUE(other == NULL);
    delete wrong;
    delete missing;
    delete other;
    remove(path.c_str());
}

VITRAL_TEST_MAIN()
