#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/music/DmxInstrumentBankPersistence.h"
#include "vsdk/toolkit/media/music/DmxInstrumentBank.h"

/**
The tests of DmxInstrumentBankPersistence, with their helpers.
*/
class DmxInstrumentBankPersistenceTest : public ::testing::Test
{
  protected:
    static constexpr int COUNT = DmxInstrumentBank::PROGRAMS + DmxInstrumentBank::PERCUSSIONS;

    /**
    A GENMIDI lump with a header: the instrument i has the flags i % 8, its fine tuning and its fixed note are i,
    the bytes of its voices count from i, the offset of the notes of its first voice is -i and its name is "I" and
    i; the lump has size bytes, or all of them when size is negative
    */
    static java::ArrayList<unsigned char> lumpOf(const char *header, int size);

    static DmxInstrumentBank *read(const java::ArrayList<unsigned char> &bytes);
};

constexpr int DmxInstrumentBankPersistenceTest::COUNT;

java::ArrayList<unsigned char> DmxInstrumentBankPersistenceTest::lumpOf(const char *header, int size)
{
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < DmxInstrumentBankPersistence::HEADER_SIZE; i++)
    {
        bytes.add(static_cast<unsigned char>(header[i]));
    }
    for (int i = 0; i < COUNT; i++)
    {
        bytes.add(static_cast<unsigned char>(i % 8));
        bytes.add(0);
        bytes.add(static_cast<unsigned char>(i));
        bytes.add(static_cast<unsigned char>(i));
        for (int voice = 0; voice < 2; voice++)
        {
            for (int k = 0; k < 14; k++)
            {
                bytes.add(static_cast<unsigned char>((i + k) & 0xFF));
            }
            const int offset = voice == 0 ? -i : 0;
            bytes.add(static_cast<unsigned char>(offset & 0xFF));
            bytes.add(static_cast<unsigned char>((offset >> 8) & 0xFF));
        }
    }
    for (int i = 0; i < COUNT; i++)
    {
        const java::String name = java::String("I") + java::String::format("%d", i);
        for (int k = 0; k < DmxInstrumentBankPersistence::NAME_SIZE; k++)
        {
            bytes.add(static_cast<unsigned char>(k < name.length() ? name.charAt(k) : 0));
        }
    }
    while (size >= 0 && static_cast<int>(bytes.size()) > size)
    {
        bytes.remove(static_cast<long>(bytes.size()) - 1);
    }
    return bytes;
}

DmxInstrumentBank *DmxInstrumentBankPersistenceTest::read(const java::ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    DmxInstrumentBank *bank = nullptr;
    try
    {
        bank = DmxInstrumentBankPersistence::importInstrumentBank(*in, static_cast<int>(bytes.size()));
    }
    catch (const java::IOException &)
    {
        bank = nullptr;
    }
    delete in;
    return bank;
}

TEST_F(DmxInstrumentBankPersistenceTest, ReadsTheInstrumentsTheirVoicesAndTheirNames)
{
    // Arrange
    const java::ArrayList<unsigned char> bytes = lumpOf("#OPL_II#", -1);

    // Action
    DmxInstrumentBank *bank = read(bytes);

    // Assert: the program 5 and the percussion of the note 36 (the instrument 129)
    ASSERT_NE(nullptr, bank);
    ASSERT_EQ(COUNT, bank->getCount());
    const DmxInstrument &program = bank->getProgram(5);
    EXPECT_EQ(5, program.getFlags());
    EXPECT_TRUE(program.isFixedNote());
    EXPECT_TRUE(program.isDoubleVoice());
    EXPECT_EQ(5, program.getFineTuning());
    EXPECT_EQ(5, program.getFixedNote());
    EXPECT_EQ(5, program.getFirstVoice().getModulator().getTremolo());
    EXPECT_EQ(10, program.getFirstVoice().getModulator().getLevel());
    EXPECT_EQ(11, program.getFirstVoice().getFeedback());
    EXPECT_EQ(12, program.getFirstVoice().getCarrier().getTremolo());
    EXPECT_EQ(-5, program.getFirstVoice().getBaseNoteOffset());
    EXPECT_EQ(0, program.getSecondVoice().getBaseNoteOffset());
    EXPECT_TRUE(program.getName().equals("I5"));
    EXPECT_TRUE(bank->hasPercussion(36));
    EXPECT_FALSE(bank->hasPercussion(34));
    EXPECT_FALSE(bank->hasPercussion(82));
    EXPECT_TRUE(bank->getPercussion(36).getName().equals("I129"));
    delete bank;
}

TEST_F(DmxInstrumentBankPersistenceTest, DoesNotReadAnotherHeaderNorACutLump)
{
    // Arrange
    const java::ArrayList<unsigned char> other = lumpOf("#OPL_I#!", -1);
    const java::ArrayList<unsigned char> cut = lumpOf("#OPL_II#", static_cast<int>(lumpOf("#OPL_II#", -1).size()) - 1);

    // Action
    DmxInstrumentBank *fromOther = read(other);
    DmxInstrumentBank *fromCut = read(cut);

    // Assert
    EXPECT_EQ(nullptr, fromOther);
    EXPECT_EQ(nullptr, fromCut);
}
