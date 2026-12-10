#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/music/MusPersistence.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of MusPersistence, with their helpers.
*/
class MusPersistenceTest
{
  protected:
    /**
    A MUS lump: the header (the score starts at 16) and the events
    */
    static ArrayList<unsigned char> musOf(const unsigned char *events, long length);

    static MidiSequence *read(MusPersistence &reader, const ArrayList<unsigned char> &bytes);

    static void expectTrack(const MidiSequence &sequence, const unsigned char *expected, long length);
};

ArrayList<unsigned char> MusPersistenceTest::musOf(const unsigned char *events, long length)
{
    long i;
    const unsigned char header[] = { 'M', 'U', 'S', 0x1A, ((unsigned char)(length)), 0, 16, 0, 1, 0, 0, 0,
                                     0, 0, 0, 0 };
    ArrayList<unsigned char> bytes;
    for (i = 0; i < ((long)(sizeof(header))); i++)
    {
        bytes.add(header[i]);
    }
    for (i = 0; i < length; i++)
    {
        bytes.add(events[i]);
    }
    return bytes;
}

MidiSequence *MusPersistenceTest::read(MusPersistence &reader, const ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));
    String problem;
    MidiSequence *sequence = reader.importMus(*in, ((long)(bytes.size())), &problem);
    delete in;
    return sequence;
}

void MusPersistenceTest::expectTrack(const MidiSequence &sequence, const unsigned char *expected, long length)
{
    ASSERT_EQ(1, sequence.getTrackCount());
    const ArrayList<unsigned char> &track = sequence.getTrack(0);
    ASSERT_EQ(length, ((long)(track.size())));
    for (long i = 0; i < length; i++)
    {
        if (!EXPECT_EQ(expected[i], track.get(i)))
        {
            printf("byte %ld\n", (long)(i));
        }
    }
}

TEST_F(MusPersistenceTest, ConvertsTheEventsAndTheDelays)
{
    // Arrange: a key pressed with a velocity, the key released and 128 ticks, and the end of the score
    const unsigned char events[] = { 0x10, 0x80 | 60, 100, 0x80, 60, 0x81, 0x00, 0x60 };
    MusPersistence reader;

    // Action
    MidiSequence *sequence = read(reader, musOf(events, sizeof(events)));

    // Assert: all the notes off at the first use of the channel, then the events, the delay and the end
    ASSERT_NE(NULL, sequence);
    EXPECT_EQ(MidiSequence::ONE_TRACK, sequence->getFormat());
    EXPECT_EQ(MusPersistence::DIVISION, sequence->getDivision());
    const unsigned char expected[] = { 0x00, 0xB0, 0x7B, 0x00, 0x00, 0x90, 60, 100, 0x00, 0x80, 60, 0x00,
                                       0x81, 0x00, 0xFF, 0x2F, 0x00 };
    expectTrack(*sequence, expected, sizeof(expected));
    delete sequence;
}

TEST_F(MusPersistenceTest, KeepsTheVelocitiesFromOneScoreToTheNext)
{
    // Arrange: a score that gives a velocity, and one that does not
    const unsigned char loud[] = { 0x10, 0x80 | 60, 100, 0x60 };
    const unsigned char plain[] = { 0x10, 62, 0x60 };
    MusPersistence reader;
    MusPersistence fresh;

    // Action
    MidiSequence *first = read(reader, musOf(loud, sizeof(loud)));
    MidiSequence *second = read(reader, musOf(plain, sizeof(plain)));
    MidiSequence *alone = read(fresh, musOf(plain, sizeof(plain)));

    // Assert: the second score has the velocity of the first; a new reader starts at 127
    ASSERT_NE(NULL, first);
    ASSERT_NE(NULL, second);
    ASSERT_NE(NULL, alone);
    EXPECT_EQ(100, second->getTrack(0).get(7));
    EXPECT_EQ(127, alone->getTrack(0).get(7));
    delete first;
    delete second;
    delete alone;
}

TEST_F(MusPersistenceTest, RejectsAScoreWithoutItsEndOrWithAnUnknownEvent)
{
    // Arrange
    const unsigned char unfinished[] = { 0x10, 60 };
    const unsigned char unknown[] = { 0x50, 0x60 };
    MusPersistence reader;

    // Action and assert
    EXPECT_EQ(NULL, read(reader, musOf(unfinished, sizeof(unfinished))));
    EXPECT_EQ(NULL, read(reader, musOf(unknown, sizeof(unknown))));
}

TEST_F(MusPersistenceTest, RejectsACutHeaderAndAScoreThatStartsAtTheEnd)
{
    // Arrange
    const unsigned char events[] = { 0x90, 60, 0x05, 0x60 };
    const ArrayList<unsigned char> whole = musOf(events, sizeof(events));
    ArrayList<unsigned char> cut;
    for (long i = 0; i < 10; i++)
    {
        cut.add(whole.get(i));
    }
    ArrayList<unsigned char> late = whole;
    late.set(6, ((unsigned char)(whole.size())));
    MusPersistence reader;

    // Action
    MidiSequence *fromWhole = read(reader, whole);

    // Assert: the whole score is read, with the delay of 5 before the end
    ASSERT_NE(NULL, fromWhole);
    const unsigned char expected[] = { 0x00, 0xB0, 0x7B, 0x00, 0x00, 0x90, 60, 127, 0x05, 0xFF, 0x2F, 0x00 };
    expectTrack(*fromWhole, expected, sizeof(expected));
    delete fromWhole;
    EXPECT_EQ(NULL, read(reader, cut));
    EXPECT_EQ(NULL, read(reader, late));
}

TEST_F(MusPersistenceTest, ConvertsTheMusicOfDoom)
{
    // Arrange
    const String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == NULL)
    {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }
    String problem;
    WadDirectory directory;
    ASSERT_TRUE(WadArchivePersistence::importDirectory(*in, &directory, &problem));
    MusPersistence reader;
    long converted = 0;
    long music = 0;

    // Action: every lump of music (D_*)
    for (long i = 0; i < directory.getLumpCount(); i++)
    {
        const WadLump &lump = directory.getLump(i);
        if (!lump.getName().startsWith("D_"))
        {
            continue;
        }
        music++;
        in->seek(lump.getPosition());
        MidiSequence *sequence = reader.importMus(*in, lump.getSize(), &problem);
        if (sequence != NULL && sequence->getTrackCount() == 1 && sequence->getTrack(0).size() > 4)
        {
            converted++;
        }
        delete sequence;
    }
    in->close();
    delete in;

    // Assert
    EXPECT_GT(music, 0);
    EXPECT_EQ(music, converted);
}

VITRAL_TEST_MAIN()
