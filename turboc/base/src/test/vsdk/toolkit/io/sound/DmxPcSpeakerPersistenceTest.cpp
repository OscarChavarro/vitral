#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/sound/DmxPcSpeakerPersistence.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSound.h"

/**
The tests of DmxPcSpeakerPersistence, with their helpers.
*/
class DmxPcSpeakerPersistenceTest
{
  protected:
    /**
    A PC speaker lump of a format and a declared number of tones, with tones tones (the tone i is i + 1)
    */
    static ArrayList<unsigned char> lumpOf(long format, long declared, long tones);

    static PcSpeakerSound *read(const ArrayList<unsigned char> &bytes);
};

ArrayList<unsigned char> DmxPcSpeakerPersistenceTest::lumpOf(long format, long declared, long tones)
{
    ArrayList<unsigned char> bytes;
    bytes.add(((unsigned char)(format)));
    bytes.add(0);
    bytes.add(((unsigned char)(declared & 0xFF)));
    bytes.add(((unsigned char)(declared >> 8)));
    for (long i = 0; i < tones; i++)
    {
        bytes.add(((unsigned char)(i + 1)));
    }
    return bytes;
}

PcSpeakerSound *DmxPcSpeakerPersistenceTest::read(const ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));
    String problem;
    PcSpeakerSound *sound = DmxPcSpeakerPersistence::importSound(*in, ((long)(bytes.size())), &problem);
    delete in;
    return sound;
}

TEST_F(DmxPcSpeakerPersistenceTest, ReadsTheDeclaredTones)
{
    // Arrange: 3 tones declared, 5 in the lump
    const ArrayList<unsigned char> bytes = lumpOf(0, 3, 5);

    // Action
    PcSpeakerSound *sound = read(bytes);

    // Assert
    ASSERT_NE(NULL, sound);
    ASSERT_EQ(3, sound->getLength());
    EXPECT_EQ(1, sound->getTone(0));
    EXPECT_EQ(3, sound->getTone(2));
    delete sound;
}

TEST_F(DmxPcSpeakerPersistenceTest, DoesNotReadWhatDmxDoesNotPlay)
{
    // Arrange: a digitized sound, and more tones declared than the lump has
    const ArrayList<unsigned char> digitized = lumpOf(3, 3, 5);
    const ArrayList<unsigned char> cut = lumpOf(0, 6, 5);

    // Action
    PcSpeakerSound *fromDigitized = read(digitized);
    PcSpeakerSound *fromCut = read(cut);

    // Assert
    EXPECT_EQ(NULL, fromDigitized);
    EXPECT_EQ(NULL, fromCut);
}

VITRAL_TEST_MAIN()
