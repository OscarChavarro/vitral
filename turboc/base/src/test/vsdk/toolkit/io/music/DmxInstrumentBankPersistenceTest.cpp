#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/music/DmxInstrumentBankPersistence.h"
#include "vsdk/toolkit/media/music/DmxInstrumentBank.h"

/**
The tests of DmxInstrumentBankPersistence, with their helpers.
*/
class DmxInstrumentBankPersistenceTest
{
  protected:
    enum { COUNT = DmxInstrumentBank::PROGRAMS + DmxInstrumentBank::PERCUSSIONS };

    /**
    A GENMIDI lump with a header: the instrument i has the flags i % 8, its fine tuning and its fixed note are i,
    the bytes of its voices count from i, the offset of the notes of its first voice is -i and its name is "I" and
    i; the lump has size bytes, or all of them when size is negative
    */
    static ArrayList<unsigned char> lumpOf(const char *header, long size);

    static DmxInstrumentBank *read(const ArrayList<unsigned char> &bytes);
};


ArrayList<unsigned char> DmxInstrumentBankPersistenceTest::lumpOf(const char *header, long size)
{
    long i;
    ArrayList<unsigned char> bytes;
    for (i = 0; i < DmxInstrumentBankPersistence::HEADER_SIZE; i++)
    {
        bytes.add(((unsigned char)(header[i])));
    }
    for (i = 0; i < COUNT; i++)
    {
        bytes.add(((unsigned char)(i % 8)));
        bytes.add(0);
        bytes.add(((unsigned char)(i)));
        bytes.add(((unsigned char)(i)));
        for (long voice = 0; voice < 2; voice++)
        {
            for (long k = 0; k < 14; k++)
            {
                bytes.add(((unsigned char)((i + k) & 0xFF)));
            }
            const long offset = voice == 0 ? -i : 0;
            bytes.add(((unsigned char)(offset & 0xFF)));
            bytes.add(((unsigned char)((offset >> 8) & 0xFF)));
        }
    }
    for (i = 0; i < COUNT; i++)
    {
        String name("I");
        name += String::valueOf(i);
        for (long k = 0; k < DmxInstrumentBankPersistence::NAME_SIZE; k++)
        {
            bytes.add(((unsigned char)(k < name.length() ? name.charAt(k) : 0)));
        }
    }
    while (size >= 0 && ((long)(bytes.size())) > size)
    {
        bytes.remove(((long)(bytes.size())) - 1);
    }
    return bytes;
}

DmxInstrumentBank *DmxInstrumentBankPersistenceTest::read(const ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));
    // C++ port note: a reader that fails reports the problem (the IOException of the cpp port)
    String problem;
    DmxInstrumentBank *bank = DmxInstrumentBankPersistence::importInstrumentBank(*in, ((long)(bytes.size())), &problem);
    delete in;
    return bank;
}

TEST_F(DmxInstrumentBankPersistenceTest, ReadsTheInstrumentsTheirVoicesAndTheirNames)
{
    // Arrange
    const ArrayList<unsigned char> bytes = lumpOf("#OPL_II#", -1);

    // Action
    DmxInstrumentBank *bank = read(bytes);

    // Assert: the program 5 and the percussion of the note 36 (the instrument 129)
    ASSERT_NE(NULL, bank);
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
    const ArrayList<unsigned char> other = lumpOf("#OPL_I#!", -1);
    const ArrayList<unsigned char> cut = lumpOf("#OPL_II#", ((long)(lumpOf("#OPL_II#", -1).size())) - 1);

    // Action
    DmxInstrumentBank *fromOther = read(other);
    DmxInstrumentBank *fromCut = read(cut);

    // Assert
    EXPECT_EQ(NULL, fromOther);
    EXPECT_EQ(NULL, fromCut);
}

VITRAL_TEST_MAIN()
