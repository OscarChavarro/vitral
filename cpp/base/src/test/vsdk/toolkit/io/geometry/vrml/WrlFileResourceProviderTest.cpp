#include <string>
#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlFileResourceProvider.h"
#include "vsdk/toolkit/media/image/Image.h"

namespace {

const char *const ETC = VITRAL_REPOSITORY_ROOT "/etc";

/// The first bytes of a resource, which is closed
std::string
firstBytesOf(PersistenceElement *source, int count)
{
    std::string text;
    int value = 0;
    while ( static_cast<int>(text.size()) < count && source->readUInt8(&value) == PERSISTENCE_OK ) {
        text += static_cast<char>(value);
    }
    delete source;
    return text;
}

}

TEST(WrlFileResourceProviderTest, OnlyFileUrlsHaveAPath)
{
    const char *const cases[][2] = {
        { "file:///home/scene.wrl", "/home/scene.wrl" },
        { "file:scene.wrl", "scene.wrl" },
        { "parts/scene.wrl", "parts/scene.wrl" },
        { "C:/scene.wrl", "C:/scene.wrl" },
        { "a b:c.wrl", "a b:c.wrl" },
        { "http://host/scene.wrl", "" },
        { "urn:inet:scene", "" },
        { "x-3d+v1.0:scene", "" }
    };
    for ( const char *const *each : cases ) {
        EXPECT_STREQ(WrlFileResourceProvider::pathOf(each[0]).c_str(), each[1]) << each[0];
    }
}

TEST(WrlFileResourceProviderTest, OpensPlainAndCompressedFiles)
{
    WrlFileResourceProvider provider;
    const char *const names[] = { "earth.wrl", "earth.wrl.gz" };
    for ( const char *name : names ) {
        PersistenceElement *source =
            provider.open(java::String((std::string("file://") + ETC + "/geometry/vrml/" + name).c_str()));
        ASSERT_NE(source, nullptr) << name;
        EXPECT_EQ(firstBytesOf(source, 15), "#VRML V2.0 utf8") << name;
    }
}

TEST(WrlFileResourceProviderTest, GivesNothingForMissingFilesAndOtherSchemes)
{
    WrlFileResourceProvider provider;
    EXPECT_EQ(provider.open("http://localhost/scene.wrl"), nullptr);
    EXPECT_EQ(provider.open("/nonexistent/scene.wrl"), nullptr);
    EXPECT_EQ(provider.readImage("http://localhost/image.png"), nullptr);
    EXPECT_EQ(provider.readImage("/nonexistent/image.png"), nullptr);
}

TEST(WrlFileResourceProviderTest, ReadsImages)
{
    WrlFileResourceProvider provider;
    Image *image = provider.readImage(java::String((std::string(ETC) + "/icons/marker72.png").c_str()));
    ASSERT_NE(image, nullptr);
    EXPECT_EQ(image->getXSize(), 24);
    EXPECT_EQ(image->getYSize(), 24);
    delete image;
}
