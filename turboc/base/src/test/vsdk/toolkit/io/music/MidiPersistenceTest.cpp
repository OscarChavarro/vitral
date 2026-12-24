#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/ByteArrayOutputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/music/MidiPersistence.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

/**
The tests of MidiPersistence, with their helpers.
*/
class MidiPersistenceTest
{
  protected:
    static ArrayList<unsigned char> bytesOf(const unsigned char *data, long length);

    static MidiSequence *read(const ArrayList<unsigned char> &bytes, String *outProblem);
};

ArrayList<unsigned char> MidiPersistenceTest::bytesOf(const unsigned char *data, long length)
{
    long i;
    ArrayList<unsigned char> bytes;
    for (i = 0; i < length; i++)
    {
        bytes.add(data[i]);
    }
    return bytes;
}

MidiSequence *MidiPersistenceTest::read(const ArrayList<unsigned char> &bytes, String *outProblem)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), (int)bytes.size());
    MidiSequence *sequence = MidiPersistence::importMidi(*in, bytes.size(), outProblem);
    delete in;
    return sequence;
}

TEST_F(MidiPersistenceTest, WritesAndReadsTheTracks)
{
    // Arrange
    ArrayList<MidiTrack> tracks;
    MidiTrack first;
    first.addEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 2, 0x3C, 0x64));
    first.addEvent(MidiEvent::ofMeta(300, MidiEventMetaType::END_OF_TRACK, ArrayList<int>()));
    MidiTrack second;
    second.addEvent(MidiEvent::ofMeta(0, MidiEventMetaType::END_OF_TRACK, ArrayList<int>()));
    tracks.add(first);
    tracks.add(second);
    const MidiSequence sequence(MidiSequence::SIMULTANEOUS_TRACKS, 96, tracks);
    ByteArrayOutputStream bytes;
    FilePersistenceElement *out = new FilePersistenceElement(&bytes);

    // Action
    String problem;
    const BOOLEAN exported = MidiPersistence::exportMidi(sequence, *out, &problem);
    delete out;
    const ArrayList<unsigned char> written = bytesOf(bytes.toByteArray(), bytes.size());
    MidiSequence *read_ = read(written, &problem);

    // Assert: the header and two chunks, and the same sequence back
    EXPECT_TRUE(exported);
    ASSERT_EQ(14 + 8 + 9 + 8 + 4, written.size());
    EXPECT_EQ('M', written.get(0));
    EXPECT_EQ('d', written.get(3));
    EXPECT_EQ(1, written.get(9));
    EXPECT_EQ(2, written.get(11));
    EXPECT_EQ(96, written.get(13));
    ASSERT_NE(NULL, read_);
    EXPECT_EQ(MidiSequence::SIMULTANEOUS_TRACKS, read_->getFormat());
    EXPECT_EQ(96, read_->getDivision());
    ASSERT_EQ(2, read_->getTrackCount());
    ASSERT_EQ(2, read_->getTrack(0).getEventCount());
    EXPECT_EQ(2, read_->getTrack(0).getEvent(0).getChannel());
    EXPECT_EQ(0x64, read_->getTrack(0).getEvent(0).getData(1));
    EXPECT_EQ(300, read_->getTrack(0).getLastTick());
    EXPECT_EQ(1, read_->getTrack(1).getEventCount());
    delete read_;
}

TEST_F(MidiPersistenceTest, SkipsALongerHeaderAndTheChunksOfOtherTypes)
{
    // Arrange: a header of 8 bytes, a chunk of another type, and a track
    const unsigned char data[] = { 'M', 'T', 'h', 'd', 0, 0, 0, 8, 0, 0, 0, 1, 0, 70, 0xAA, 0xBB,
                                   'X', 'Y', 'Z', 'W', 0, 0, 0, 2, 1, 2,
                                   'M', 'T', 'r', 'k', 0, 0, 0, 4, 0x00, 0xFF, 0x2F, 0x00 };

    // Action
    String problem;
    MidiSequence *sequence = read(bytesOf(data, sizeof(data)), &problem);

    // Assert
    ASSERT_NE(NULL, sequence);
    EXPECT_EQ(MidiSequence::ONE_TRACK, sequence->getFormat());
    EXPECT_EQ(70, sequence->getDivision());
    ASSERT_EQ(1, sequence->getTrackCount());
    EXPECT_TRUE(sequence->getTrack(0).getEvent(0).getCommand() == MidiEventCommand::META);
    delete sequence;
}

TEST_F(MidiPersistenceTest, ReadsTheRunningStatusTheMetaEventsAndTheExclusiveOnes)
{
    // Arrange: a name, a tempo, an exclusive message, two notes with one status, a program and the end
    const unsigned char data[] = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 96,
                                   'M', 'T', 'r', 'k', 0, 0, 0, 34,
                                   0, 0xFF, 0x03, 2, 'H', 'i', 0, 0xFF, 0x51, 3, 0x07, 0xA1, 0x20,
                                   0, 0xF0, 2, 0x43, 0xF7, 0, 0x91, 60, 100, 0x60, 60, 0,
                                   0, 0xC1, 30, 0, 0xFF, 0x2F, 0, 9, 9 };

    // Action
    String problem;
    MidiSequence *sequence = read(bytesOf(data, sizeof(data)), &problem);

    // Assert
    ASSERT_NE(NULL, sequence);
    const MidiTrack &track = sequence->getTrack(0);
    ASSERT_EQ(7, track.getEventCount());
    EXPECT_STREQ("Hi", track.getName().c_str());
    EXPECT_EQ(500000, track.getEvent(1).getTempo());
    EXPECT_TRUE(track.getEvent(2).getCommand() == MidiEventCommand::SYSTEM_EXCLUSIVE);
    EXPECT_EQ(2, track.getEvent(2).getDataCount());
    EXPECT_TRUE(track.getEvent(3).isKeyPress());
    EXPECT_TRUE(track.getEvent(4).isKeyRelease());
    EXPECT_EQ(96, track.getEvent(4).getTick());
    EXPECT_EQ(1, track.getEvent(5).getDataCount());
    EXPECT_STREQ("channel 2: program 30 Distortion Guitar", track.getEvent(5).describe().c_str());
    delete sequence;
}

TEST_F(MidiPersistenceTest, RejectsWhatIsNotAMidiFileAndATrackCutInsideAnEvent)
{
    // Arrange
    const unsigned char mus[] = { 'M', 'U', 'S', 0x1A, 0, 0, 16, 0, 1, 0, 0, 0, 0, 0, 0x60, 0 };
    const unsigned char cut[] = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 70,
                                  'M', 'T', 'r', 'k', 0, 0, 0, 9, 0x00, 0x91, 60 };

    String musProblem;
    String cutProblem;

    // Action and assert: NULL with the problem (the IOException of the cpp port)
    EXPECT_EQ(NULL, read(bytesOf(mus, sizeof(mus)), &musProblem));
    EXPECT_STREQ("MidiPersistence: not a Standard MIDI File", musProblem.c_str());
    EXPECT_EQ(NULL, read(bytesOf(cut, sizeof(cut)), &cutProblem));
    EXPECT_STREQ("MidiPersistence: a track ends inside an event", cutProblem.c_str());
}

TEST_F(MidiPersistenceTest, TakesATrackWhoseLengthGoesPastTheEndOfTheFile)
{
    // Arrange: a length of 9 for the 4 bytes of the end event
    const unsigned char data[] = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 70,
                                   'M', 'T', 'r', 'k', 0, 0, 0, 9, 0x00, 0xFF, 0x2F, 0x00 };
    String problem;

    // Action
    MidiSequence *sequence = read(bytesOf(data, sizeof(data)), &problem);

    // Assert
    ASSERT_NE(NULL, sequence);
    ASSERT_EQ(1, sequence->getTrackCount());
    ASSERT_EQ(1, sequence->getTrack(0).getEventCount());
    EXPECT_TRUE(sequence->getTrack(0).getEvent(0).getCommand() == MidiEventCommand::META);
    delete sequence;
}

TEST_F(MidiPersistenceTest, TakesATrackWhoseLengthEndsInsideAnEvent)
{
    // Arrange: a length of 2 for a note and the end event, and then a second track
    const unsigned char data[] = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1, 0, 2, 0, 70,
                                   'M', 'T', 'r', 'k', 0, 0, 0, 2, 0x00, 0x91, 60, 100, 0x10, 0xFF, 0x2F, 0x00,
                                   'M', 'T', 'r', 'k', 0, 0, 0, 4, 0x00, 0xFF, 0x2F, 0x00 };
    String problem;

    // Action
    MidiSequence *sequence = read(bytesOf(data, sizeof(data)), &problem);

    // Assert: the events say where the first track ends
    ASSERT_NE(NULL, sequence);
    ASSERT_EQ(2, sequence->getTrackCount());
    ASSERT_EQ(2, sequence->getTrack(0).getEventCount());
    EXPECT_TRUE(sequence->getTrack(0).getEvent(0).isKeyPress());
    EXPECT_EQ(16, sequence->getTrack(0).getLastTick());
    EXPECT_EQ(1, sequence->getTrack(1).getEventCount());
    delete sequence;
}

VITRAL_TEST_MAIN()
