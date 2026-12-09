#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/music/DmxGusPatchTablePersistence.h"
#include "vsdk/toolkit/media/music/DmxGusPatchTable.h"

/**
The tests of DmxGusPatchTablePersistence, with their helpers.
*/
class DmxGusPatchTablePersistenceTest : public ::testing::Test
{
  protected:
    static DmxGusPatchTable *read(const char *text);
};

DmxGusPatchTable *DmxGusPatchTablePersistenceTest::read(const char *text)
{
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; text[i] != 0; i++)
    {
        bytes.add(static_cast<unsigned char>(text[i]));
    }
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    DmxGusPatchTable *table = nullptr;
    try
    {
        table = DmxGusPatchTablePersistence::importPatchTable(*in, static_cast<int>(bytes.size()));
    }
    catch (const java::IOException &)
    {
        table = nullptr;
    }
    delete in;
    return table;
}

TEST_F(DmxGusPatchTablePersistenceTest, ReadsTheLinesOfThePatches)
{
    // Arrange: comments, an empty line, a line with too few fields, spaces and the line ends of DOS
    const char *text = "# The patches\r\n"
                       "\r\n"
                       "0, 2, 1, 0, 0, acpiano # a comment\r\n"
                       "1,2,3\r\n"
                       " 163 , 128, 129, 130, 163 , bdrum1";

    // Action
    DmxGusPatchTable *table = read(text);

    // Assert
    ASSERT_NE(nullptr, table);
    ASSERT_EQ(2, table->getCount());
    EXPECT_EQ(0, table->getPatch(0).getInstrument());
    EXPECT_EQ(2, table->getPatch(0).getPatch(0));
    EXPECT_EQ(1, table->getPatch(0).getPatch(1));
    EXPECT_TRUE(table->getPatch(0).getName().equals("acpiano"));
    EXPECT_EQ(163, table->getPatch(1).getPatch(3));
    EXPECT_TRUE(table->getPatch(1).getName().equals("bdrum1"));
    EXPECT_EQ(1, table->find(163));
    EXPECT_EQ(-1, table->find(5));
    delete table;
}

TEST_F(DmxGusPatchTablePersistenceTest, TheTextEndsAtItsFirstNullCharacter)
{
    // Arrange: a line, a null character and another line
    const char text[] = "0, 2, 1, 0, 0, acpiano\n\0" "1, 2, 1, 0, 0, brpiano\n";
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < static_cast<int>(sizeof(text)) - 1; i++)
    {
        bytes.add(static_cast<unsigned char>(text[i]));
    }
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));

    // Action
    DmxGusPatchTable *table = DmxGusPatchTablePersistence::importPatchTable(*in, static_cast<int>(bytes.size()));
    delete in;

    // Assert
    ASSERT_EQ(1, table->getCount());
    EXPECT_TRUE(table->getPatch(0).getName().equals("acpiano"));
    delete table;
}

TEST_F(DmxGusPatchTablePersistenceTest, ALineWithAWrongNumberIsNotRead)
{
    // Arrange
    const char *text = "0, 2, x, 0, 0, acpiano\n";

    // Action
    DmxGusPatchTable *table = read(text);

    // Assert
    EXPECT_EQ(nullptr, table);
}
