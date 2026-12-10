#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/ByteArrayOutputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/music/MidiPersistence.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"

/**
The tests of MidiPersistence, with their helpers.
*/
class MidiPersistenceTest
{
  protected:
    static ArrayList<unsigned char> bytesOf(const unsigned char *data, long length);

    /**
    C++ port note: the problem of the reader (the IOException of the cpp
    port) goes to outProblem
    */
    static MidiSequence *read(const ArrayList<unsigned char> &bytes, String *outProblem);
};

ArrayList<unsigned char> MidiPersistenceTest::bytesOf(const unsigned char *data, long length)
{
    ArrayList<unsigned char> bytes;
    for (long i = 0; i < length; i++)
    {
        bytes.add(data[i]);
    }
    return bytes;
}

MidiSequence *MidiPersistenceTest::read(const ArrayList<unsigned char> &bytes, String *outProblem)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));
    MidiSequence *sequence = MidiPersistence::importMidi(*in, ((long)(bytes.size())), outProblem);
    delete in;
    return sequence;
}

TEST_F(MidiPersistenceTest, WritesAndReadsTheTracks)
{
    // Arrange
    ArrayList<ArrayList<unsigned char> > tracks;
    const unsigned char first[] = { 0x00, 0x90, 0x3C, 0x64, 0x00, 0xFF, 0x2F, 0x00 };
    const unsigned char second[] = { 0x00, 0xFF, 0x2F, 0x00 };
    tracks.add(bytesOf(first, sizeof(first)));
    tracks.add(bytesOf(second, sizeof(second)));
    const MidiSequence sequence(MidiSequence::SIMULTANEOUS_TRACKS, 96, tracks);
    ByteArrayOutputStream bytes;
    FilePersistenceElement *out = new FilePersistenceElement(&bytes);

    // Action
    String problem;
    MidiPersistence::exportMidi(sequence, *out, &problem);
    delete out;
    const ArrayList<unsigned char> written = bytesOf(bytes.toByteArray(), bytes.size());
    MidiSequence *read_ = read(written, &problem);

    // Assert: the header and two chunks, and the same sequence back
    ASSERT_EQ(14 + 8 + 8 + 8 + 4, ((long)(written.size())));
    EXPECT_EQ('M', written.get(0));
    EXPECT_EQ('d', written.get(3));
    EXPECT_EQ(1, written.get(9));
    EXPECT_EQ(2, written.get(11));
    EXPECT_EQ(96, written.get(13));
    ASSERT_NE(NULL, read_);
    EXPECT_EQ(MidiSequence::SIMULTANEOUS_TRACKS, read_->getFormat());
    EXPECT_EQ(96, read_->getDivision());
    ASSERT_EQ(2, read_->getTrackCount());
    ASSERT_EQ(8, ((long)(read_->getTrack(0).size())));
    EXPECT_EQ(0x64, read_->getTrack(0).get(3));
    ASSERT_EQ(4, ((long)(read_->getTrack(1).size())));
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
    EXPECT_EQ(0xFF, sequence->getTrack(0).get(1));
    delete sequence;
}

TEST_F(MidiPersistenceTest, RejectsWhatIsNotAMidiFileAndATrackPastTheEnd)
{
    // Arrange
    const unsigned char mus[] = { 'M', 'U', 'S', 0x1A, 0, 0, 16, 0, 1, 0, 0, 0, 0, 0, 0x60, 0 };
    const unsigned char cut[] = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 70,
                                  'M', 'T', 'r', 'k', 0, 0, 0, 9, 0x00, 0xFF, 0x2F, 0x00 };

    String notMidi;
    String pastTheEnd;

    // Action and assert: C++ port note: the reader reports the problem (the
    // IOException of the cpp port) and gives no sequence
    EXPECT_EQ((MidiSequence *)NULL, read(bytesOf(mus, sizeof(mus)), &notMidi));
    EXPECT_FALSE(notMidi.isEmpty());
    EXPECT_EQ((MidiSequence *)NULL, read(bytesOf(cut, sizeof(cut)), &pastTheEnd));
    EXPECT_FALSE(pastTheEnd.isEmpty());
}

VITRAL_TEST_MAIN()
