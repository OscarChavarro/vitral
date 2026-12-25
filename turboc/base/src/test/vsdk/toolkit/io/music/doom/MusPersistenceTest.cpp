#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/ByteArrayOutputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/music/MidiPersistence.h"
#include "vsdk/toolkit/io/music/doom/MusHeader.h"
#include "vsdk/toolkit/io/music/doom/MusPersistence.h"
#include "vsdk/toolkit/io/music/doom/MusScore.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

/// The texts of the labels of a reader, with their names
class LabelTexts : public PersistenceEventSink
{
  public:
    ArrayList<String> texts;

    virtual void accept(const PersistenceEvent &event)
    {
        if (event.getOperation() == PERSISTENCE_OP_LABEL_END && event.hasValue())
        {
            String text = event.getLabelName();
            text += ": ";
            text += event.getValue();
            texts.add(text);
        }
    }
};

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
    const unsigned char header[] = { 'M', 'U', 'S', 0x1A, (unsigned char)length, 0, 16, 0, 1, 0, 0, 0,
                                     0, 0, 0, 0 };
    ArrayList<unsigned char> bytes;
    for (i = 0; i < (int)sizeof(header); i++)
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
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), (int)bytes.size());
    String problem;
    MidiSequence *sequence = reader.importMus(*in, bytes.size(), &problem);
    delete in;
    return sequence;
}

void MusPersistenceTest::expectTrack(const MidiSequence &sequence, const unsigned char *expected, long length)
{
    long i;
    // The track as the bytes of its chunk in a MIDI file: after the header and the one of the chunk
    const int start = 22;
    ByteArrayOutputStream bytes;
    ASSERT_EQ(1, sequence.getTrackCount());
    FilePersistenceElement *out = new FilePersistenceElement(&bytes);
    String problem;
    MidiPersistence::exportMidi(sequence, *out, &problem);
    delete out;
    ASSERT_EQ(start + length, bytes.size());
    const unsigned char *file = bytes.toByteArray();
    for (i = 0; i < length; i++)
    {
        if (!EXPECT_EQ(expected[i], file[start + i]))
        {
            printf("byte %ld\n", i);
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
    EXPECT_EQ(100, second->getTrack(0).getEvent(1).getData(1));
    EXPECT_EQ(127, alone->getTrack(0).getEvent(1).getData(1));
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
    long i;
    const unsigned char events[] = { 0x90, 60, 0x05, 0x60 };
    const ArrayList<unsigned char> whole = musOf(events, sizeof(events));
    ArrayList<unsigned char> cut;
    for (i = 0; i < 10; i++)
    {
        cut.add(whole.get(i));
    }
    ArrayList<unsigned char> late = whole;
    late.set(6, (unsigned char)whole.size());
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

TEST_F(MusPersistenceTest, ReadsTheHeaderAndFindsTheEventsOfTheLump)
{
    // Arrange: two instruments, and two keys of two channels with a program before
    const unsigned char data[] = { 'M', 'U', 'S', 0x1A, 11, 0, 20, 0, 2, 0, 1, 0, 2, 0, 0, 0, 30, 0, 135, 0,
                                   0x40, 0, 30, 0x10, 40, 0x9F, 35, 0x05, 0x81, 40, 0x03, 0x60 };
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(data, (int)sizeof(data));
    MusPersistence reader;

    // Action
    String problem;
    MusScore *score = reader.importScore(*in, (long)sizeof(data), &problem);
    delete in;

    // Assert: the conversion adds an event at the first use of the channels 0 and 1
    ASSERT_NE(NULL, score);
    EXPECT_EQ(11, score->getHeader().getScoreLength());
    EXPECT_EQ(20, score->getHeader().getScoreStart());
    EXPECT_EQ(2, score->getHeader().getPrimaryChannels());
    EXPECT_EQ(1, score->getHeader().getSecondaryChannels());
    EXPECT_EQ(2, score->getHeader().getInstrumentCount());
    EXPECT_EQ(135, score->getHeader().getInstrument(1));
    const MidiTrack &track = score->getSequence().getTrack(0);
    EXPECT_EQ(5, score->getEventCount());
    EXPECT_EQ(7, track.getEventCount());
    EXPECT_EQ(1, score->getMidiEventOf(0));
    EXPECT_TRUE(track.getEvent(1).getCommand() == MidiEventCommand::PROGRAM_CHANGE);
    EXPECT_EQ(3, score->getMidiEventOf(2));
    EXPECT_EQ(9, track.getEvent(3).getChannel());
    EXPECT_EQ(5, score->getMidiEventOf(3));
    EXPECT_EQ(5, track.getEvent(5).getTick());
    EXPECT_EQ(8, track.getEvent(6).getTick());
    EXPECT_EQ(4, score->findEventOf(6));
    EXPECT_EQ(-1, score->findEventOf(0));
    EXPECT_EQ(-1, score->findEventOf(4));
    delete score;
}

TEST_F(MusPersistenceTest, LabelsEachEventWithWhatItIs)
{
    // Arrange
    const unsigned char events[] = { 0x90, 0x80 | 52, 100, 0x81, 0x00, 0x60 };
    const ArrayList<unsigned char> bytes = musOf(events, sizeof(events));
    LabelTexts labels;
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), (int)bytes.size());
    MonitoredPersistenceElement *monitor = new MonitoredPersistenceElement(in, &labels);
    MusPersistence reader;

    // Action
    String problem;
    MidiSequence *sequence = reader.importMus(*monitor, bytes.size(), &problem);
    delete sequence;
    delete monitor;
    delete in;

    // Assert
    ASSERT_EQ(2, labels.texts.size());
    EXPECT_STREQ("event: channel 1: note on E3, velocity 100, then 128 ticks", labels.texts.get(0).c_str());
    EXPECT_STREQ("event: end of track", labels.texts.get(1).c_str());
}

TEST_F(MusPersistenceTest, ConvertsTheMusicOfDoom)
{
    // Arrange
    long i;
    const String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == NULL)
    {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }
    WadDirectory directory;
    String problem;
    ASSERT_TRUE(WadArchivePersistence::importDirectory(*in, &directory, &problem));
    MusPersistence reader;
    int converted = 0;
    int music = 0;

    // Action: every lump of music (D_*)
    for (i = 0; i < directory.getLumpCount(); i++)
    {
        const WadLump &lump = directory.getLump(i);
        if (!lump.getName().startsWith("D_"))
        {
            continue;
        }
        music++;
        in->seek(lump.getPosition());
        MidiSequence *sequence = reader.importMus(*in, lump.getSize(), &problem);
        if (sequence != NULL && sequence->getTrackCount() == 1 && sequence->getTrack(0).getEventCount() > 1)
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
