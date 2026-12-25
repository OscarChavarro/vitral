#include <gtest/gtest.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/glsl/GlslFolderSourceReader.h"
#include "vsdk/toolkit/render/glsl/GlslProgramComposition.h"

/**
Exercises the description of a GLSL program, and the reader of its files.
*/

TEST(GlslProgramCompositionTest, given_boundModules_when_reading_then_theyKeepTheirOrderAndGiveTheKey)
{
    // 1. Arrange
    GlslProgramComposition composition("v.glsl", "f.glsl");

    // Action
    composition.addModule("light", "red");
    composition.addModule("fog", "dense");
    composition.addModule("light", "blue");

    // Assert
    EXPECT_STREQ(composition.getVertexShaderFile().c_str(), "v.glsl");
    EXPECT_STREQ(composition.getFragmentShaderFile().c_str(), "f.glsl");
    ASSERT_EQ(composition.getBindingCount(), 3);
    EXPECT_STREQ(composition.getBindingSlot(1).c_str(), "fog");
    EXPECT_STREQ(composition.getBindingModule(1).c_str(), "dense");
    EXPECT_TRUE(composition.hasSlot("light"));
    EXPECT_FALSE(composition.hasSlot("shadow"));
    ASSERT_EQ(composition.getModules("light").size(), 2);
    EXPECT_STREQ(composition.getModules("light").get(0).c_str(), "red");
    EXPECT_STREQ(composition.getModules("light").get(1).c_str(), "blue");
    EXPECT_EQ(composition.getModules("shadow").size(), 0);
    EXPECT_STREQ(composition.getKey().c_str(), "v.glsl|f.glsl|light=red|fog=dense|light=blue");
}

TEST(GlslProgramCompositionTest, given_aFolder_when_readingItsFiles_then_theFinalSeparatorIsOptional)
{
    // 1. Arrange
    const char* temporary = std::getenv("TMPDIR");
    std::string folder = std::string(temporary != nullptr ? temporary : "/tmp") + "/glslReaderXXXXXX";
    ASSERT_NE(mkdtemp(&folder[0]), nullptr);
    std::string path = folder + "/a.glsl";
    FILE* file = std::fopen(path.c_str(), "wb");
    ASSERT_NE(file, nullptr);
    std::fputs("float a;\n", file);
    std::fclose(file);
    GlslFolderSourceReader plain(folder.c_str());
    GlslFolderSourceReader withSeparator((folder + "/").c_str());
    java::String sources[3];

    // Action
    bool readPlain = plain.read("a.glsl", &sources[0]);
    bool readWithSeparator = withSeparator.read("a.glsl", &sources[1]);
    bool readAbsent = plain.read("absent.glsl", &sources[2]);
    std::remove(path.c_str());
    rmdir(folder.c_str());

    // Assert
    EXPECT_TRUE(readPlain);
    EXPECT_STREQ(sources[0].c_str(), "float a;\n");
    EXPECT_TRUE(readWithSeparator);
    EXPECT_STREQ(sources[1].c_str(), "float a;\n");
    EXPECT_FALSE(readAbsent);
}

TEST(GlslProgramCompositionTest, given_theUsualFolders_when_aShaderDoesNotExist_then_isNotRead)
{
    // 1. Arrange
    GlslFolderSourceReader reader;
    java::String source("unchanged");

    // Action
    bool read = reader.read("thisShaderDoesNotExist.glsl", &source);

    // Assert
    EXPECT_FALSE(read);
    EXPECT_STREQ(source.c_str(), "unchanged");
}
