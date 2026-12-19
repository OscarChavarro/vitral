#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/music/GusPatchPersistence.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrument.h"

/**
The tests of GusPatchPersistence, with their helpers.
*/
class GusPatchPersistenceTest
{
  protected:
    static void addNumber(ArrayList<unsigned char> &bytes, unsigned long value, int size);

    static void addText(ArrayList<unsigned char> &bytes, const char *text, int size);

    static void addBytes(ArrayList<unsigned char> &bytes, const int *values, int count);

    /**
    A patch of one instrument with one layer, whose sounds come then
    */
    static ArrayList<unsigned char> patchOf(int regions);

    static void addRegion(ArrayList<unsigned char> &bytes, long dataSize, long loopStart, long loopEnd, long root,
                          int balance, int modes, int scale);

    static SampledInstrument *read(ArrayList<unsigned char> &bytes);
};

void GusPatchPersistenceTest::addNumber(ArrayList<unsigned char> &bytes, unsigned long value, int size)
{
    int i;

    for (i = 0; i < size; i++)
    {
        bytes.add((unsigned char)((value >> (8 * i)) & 0xFF));
    }
}

void GusPatchPersistenceTest::addText(ArrayList<unsigned char> &bytes, const char *text, int size)
{
    BOOLEAN ended = FALSE;
    int i;

    for (i = 0; i < size; i++)
    {
        ended = ended || text[i] == '\0';
        bytes.add((unsigned char)(ended ? '\0' : text[i]));
    }
}

void GusPatchPersistenceTest::addBytes(ArrayList<unsigned char> &bytes, const int *values, int count)
{
    int i;

    for (i = 0; i < count; i++)
    {
        bytes.add((unsigned char)values[i]);
    }
}

ArrayList<unsigned char> GusPatchPersistenceTest::patchOf(int regions)
{
    ArrayList<unsigned char> bytes;
    addText(bytes, "GF1PATCH110", 12);
    addText(bytes, "ID#000002", 10);
    addText(bytes, "A patch of a test", 60);
    addNumber(bytes, 1, 1);
    addNumber(bytes, 14, 1);
    addNumber(bytes, 0, 1);
    addNumber(bytes, (unsigned long)regions, 2);
    addNumber(bytes, 127, 2);
    addNumber(bytes, 0, 4);
    addText(bytes, "", 36);
    addNumber(bytes, 0, 2);
    addText(bytes, "Bell", 16);
    addNumber(bytes, 0, 4);
    addNumber(bytes, 1, 1);
    addText(bytes, "", 40);
    addNumber(bytes, 0, 1);
    addNumber(bytes, 0, 1);
    addNumber(bytes, 0, 4);
    addNumber(bytes, (unsigned long)regions, 1);
    addText(bytes, "", 40);
    return bytes;
}

void GusPatchPersistenceTest::addRegion(ArrayList<unsigned char> &bytes, long dataSize, long loopStart,
                                        long loopEnd, long root, int balance, int modes, int scale)
{
    const int rates[6] = {63, 1, 64 + 32, 128 + 1, 192 + 1, 63};
    const int offsets[6] = {255, 239, 223, 15, 15, 15};
    const int tremolo[3] = {38, 76, 255};
    const int vibrato[3] = {19, 190, 64};
    addText(bytes, "sound", 7);
    addNumber(bytes, 0x48, 1);
    addNumber(bytes, (unsigned long)dataSize, 4);
    addNumber(bytes, (unsigned long)loopStart, 4);
    addNumber(bytes, (unsigned long)loopEnd, 4);
    addNumber(bytes, 22050, 2);
    addNumber(bytes, 220000L, 4);
    addNumber(bytes, 880000L, 4);
    addNumber(bytes, (unsigned long)root, 4);
    addNumber(bytes, 512, 2);
    addNumber(bytes, (unsigned long)balance, 1);
    addBytes(bytes, rates, 6);
    addBytes(bytes, offsets, 6);
    addBytes(bytes, tremolo, 3);
    addBytes(bytes, vibrato, 3);
    addNumber(bytes, (unsigned long)modes, 1);
    addNumber(bytes, 60, 2);
    addNumber(bytes, (unsigned long)scale, 2);
    addText(bytes, "", 36);
}

SampledInstrument *GusPatchPersistenceTest::read(ArrayList<unsigned char> &bytes)
{
    const int length = (int)bytes.size();
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), length);
    String problem;
    SampledInstrument *instrument = GusPatchPersistence::importPatch(*in, length, &problem);

    EXPECT_EQ(instrument == NULL, !problem.isEmpty());
    delete in;
    return instrument;
}

TEST_F(GusPatchPersistenceTest, ReadsTheSoundsOfAPatch)
{
    // Arrange: 16 bits with a loop, an envelope and the scale of a piano; and 8 unsigned bits with a fixed pitch
    ArrayList<unsigned char> bytes = patchOf(2);
    addRegion(bytes, 8, 2, 6, 440000L, 7, 1 + 4 + 32 + 64, 1024);
    addNumber(bytes, 0x8000L, 2);
    addNumber(bytes, 0x7FFF, 2);
    addNumber(bytes, 0x0001, 2);
    addNumber(bytes, 0xFFFFL, 2);
    addRegion(bytes, 3, 0, 0, 880000L, 15, 2, 0);
    addNumber(bytes, 0x80, 1);
    addNumber(bytes, 0xFF, 1);
    addNumber(bytes, 0x00, 1);

    // Action
    SampledInstrument *instrument = read(bytes);

    // Assert
    ASSERT_NE(NULL, instrument);
    EXPECT_STREQ("Bell", instrument->getName().c_str());
    ASSERT_EQ(2, instrument->getRegionCount());
    const SampledRegion &first = instrument->getRegion(0);
    ASSERT_EQ(4, first.getSamples().size());
    EXPECT_EQ(-32768L, first.getSamples().get(0));
    EXPECT_EQ(32767, first.getSamples().get(1));
    EXPECT_EQ(-1, first.getSamples().get(3));
    EXPECT_EQ(22050, first.getSampleRate());
    EXPECT_NEAR(69.0, first.getRootPitch(), 1e-9);
    EXPECT_NEAR(57.0, first.getLowPitch(), 1e-9);
    EXPECT_NEAR(81.0, first.getHighPitch(), 1e-9);
    EXPECT_DOUBLE_EQ(1.5, first.getLoopStart());
    EXPECT_DOUBLE_EQ(3.25, first.getLoopEnd());
    EXPECT_DOUBLE_EQ(0.0, first.getBalance());
    EXPECT_DOUBLE_EQ(72.0, first.pitchOf(72));
    EXPECT_TRUE(first.getEnvelope().isHeld());
    EXPECT_NEAR(0.0, first.getEnvelope().getLevel(0), 1e-9);
    EXPECT_NEAR(6.0206, first.getEnvelope().getLevel(1), 1e-9);
    EXPECT_NEAR(90.309, first.getEnvelope().getLevel(3), 1e-9);
    EXPECT_NEAR(1037.145, first.getEnvelope().getSpeed(1), 1e-2);
    EXPECT_NEAR(4.0 * 1037.145, first.getEnvelope().getSpeed(2), 1e-1);
    EXPECT_NEAR(1.0, first.getTremolo().getSweep(), 1e-9);
    EXPECT_NEAR(2.0, first.getTremolo().getFrequency(), 1e-9);
    EXPECT_NEAR(0.25, first.getTremolo().getDepth(), 1e-9);
    EXPECT_NEAR(5.0, first.getVibrato().getFrequency(), 1e-9);

    const SampledRegion &last = instrument->getRegion(1);
    ASSERT_EQ(3, last.getSamples().size());
    EXPECT_EQ(0, last.getSamples().get(0));
    EXPECT_EQ(32512, last.getSamples().get(1));
    EXPECT_EQ(-32768L, last.getSamples().get(2));
    EXPECT_FALSE(last.hasLoop());
    EXPECT_DOUBLE_EQ(1.0, last.getBalance());
    EXPECT_DOUBLE_EQ(60.0, last.pitchOf(72));
    delete instrument;
}

TEST_F(GusPatchPersistenceTest, TurnsTheSoundsInReverse)
{
    int i;

    // Arrange
    ArrayList<unsigned char> bytes = patchOf(1);
    addRegion(bytes, 4, 0, 1, 440000L, 0, 4 + 16, 1024);
    for (i = 1; i <= 4; i++)
    {
        addNumber(bytes, (unsigned long)i, 1);
    }

    // Action
    SampledInstrument *instrument = read(bytes);

    // Assert
    ASSERT_NE(NULL, instrument);
    const SampledRegion &region = instrument->getRegion(0);
    EXPECT_EQ(4 << 8, region.getSamples().get(0));
    EXPECT_EQ(1 << 8, region.getSamples().get(3));
    EXPECT_DOUBLE_EQ(2.75, region.getLoopStart());
    EXPECT_DOUBLE_EQ(3.5, region.getLoopEnd());
    EXPECT_DOUBLE_EQ(-1.0, region.getBalance());
    delete instrument;
}

TEST_F(GusPatchPersistenceTest, RejectsWhatIsNotAPatch)
{
    int i;

    // Arrange: another signature, a patch that ends in its header, one without sounds and one whose samples are missing
    ArrayList<unsigned char> other = patchOf(1);
    other.set(0, 'X');
    ArrayList<unsigned char> cut = patchOf(1);
    ArrayList<unsigned char> start;
    for (i = 0; i < 100; i++)
    {
        start.add(cut.get(i));
    }
    ArrayList<unsigned char> empty = patchOf(0);
    ArrayList<unsigned char> missing = patchOf(1);
    addRegion(missing, 100, 0, 0, 440000L, 7, 0, 1024);

    // Action and assert
    EXPECT_EQ(NULL, read(other));
    EXPECT_EQ(NULL, read(start));
    EXPECT_EQ(NULL, read(empty));
    EXPECT_EQ(NULL, read(missing));
}

VITRAL_TEST_MAIN()
