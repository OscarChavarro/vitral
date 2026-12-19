#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <string.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/music/doom/DmxGusPatchMapPersistence.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"

/**
The tests of DmxGusPatchMapPersistence, with their helpers.
*/
class DmxGusPatchMapPersistenceTest
{
  protected:
    static SampledInstrumentMap *read(const char *text, long length, int memory);
};

SampledInstrumentMap *DmxGusPatchMapPersistenceTest::read(const char *text, long length, int memory)
{
    FilePersistenceElement *in =
        FilePersistenceElement::ofBytes((const unsigned char *)text, (int)length);
    String problem;
    SampledInstrumentMap *map = DmxGusPatchMapPersistence::importPatchMap(*in, length, memory, &problem);
    delete in;
    return map;
}

TEST_F(DmxGusPatchMapPersistenceTest, ReadsTheLinesOfThePatches)
{
    // Arrange: comments, an empty line, a line with too few fields, spaces and the line ends of DOS
    const char *text = "# The patches\r\n"
                       "\r\n"
                       "0, 2, 1, 0, 0, acpiano # a comment\r\n"
                       "1,2,3\r\n"
                       "2, 2, 1, 2, 2, eguitar\r\n"
                       " 163 , 128, 129, 130, 163 , bdrum1\r\n"
                       "155, 128, 128, 128, 128, highq\r\n"
                       "128, 128, 128, 128, 128, blank";
    const long length = (int)strlen(text);

    // Action
    SampledInstrumentMap *small = read(text, length, 256);
    SampledInstrumentMap *large = read(text, length, 1024);
    SampledInstrumentMap *unlimited = read(text, length, DmxGusPatchMapPersistence::UNLIMITED_MEMORY);

    // Assert: the file of a patch is the one of the first line that has it
    ASSERT_NE(NULL, small);
    ASSERT_NE(NULL, large);
    ASSERT_NE(NULL, unlimited);
    EXPECT_STREQ("eguitar", unlimited->getProgramFile(2).c_str());
    EXPECT_STREQ("bdrum1", unlimited->getPercussionFile(35).c_str());
    EXPECT_STREQ("highq", unlimited->getPercussionFile(27).c_str());
    EXPECT_STREQ("", unlimited->getPercussionFile(0).c_str());
    EXPECT_STREQ("acpiano", small->getProgramFile(0).c_str());
    EXPECT_STREQ("", small->getProgramFile(1).c_str());
    EXPECT_STREQ("acpiano", small->getProgramFile(2).c_str());
    EXPECT_STREQ("eguitar", large->getProgramFile(2).c_str());
    EXPECT_STREQ("bdrum1", large->getPercussionFile(35).c_str());
    EXPECT_STREQ("", large->getPercussionFile(36).c_str());
    delete small;
    delete unlimited;
    delete large;
}

TEST_F(DmxGusPatchMapPersistenceTest, TheTextEndsAtItsFirstNullCharacter)
{
    // Arrange: a line, a null character and another line
    const char text[] = "0, 2, 1, 0, 0, acpiano\n\0" "1, 2, 1, 0, 0, brpiano\n";

    // Action
    SampledInstrumentMap *map = read(text, (int)sizeof(text) - 1, 1024);

    // Assert
    ASSERT_NE(NULL, map);
    EXPECT_STREQ("acpiano", map->getProgramFile(0).c_str());
    EXPECT_STREQ("", map->getProgramFile(1).c_str());
    delete map;
}

TEST_F(DmxGusPatchMapPersistenceTest, ALineWithAWrongNumberIsNotRead)
{
    // Arrange
    const char *text = "0, 2, x, 0, 0, acpiano\n";

    // Action
    SampledInstrumentMap *map = read(text, (int)strlen(text), 1024);

    // Assert
    EXPECT_EQ(NULL, map);
}

VITRAL_TEST_MAIN()
