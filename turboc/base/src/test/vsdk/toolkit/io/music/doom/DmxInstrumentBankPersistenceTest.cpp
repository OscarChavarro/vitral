#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceEvent.h"
#include "vsdk/toolkit/io/PersistenceEventSink.h"
#include "vsdk/toolkit/io/music/doom/DmxInstrumentBankPersistence.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/OplRegisters.h"

/**
The texts of the labels of a reader
*/
class LabelTexts : public PersistenceEventSink
{
  public:
    ArrayList<String> texts;

    virtual void accept(const PersistenceEvent &event)
    {
        if (event.getOperation() == PERSISTENCE_OP_LABEL_END && event.hasValue())
        {
            String text = event.getLabelName();
            text += "=";
            text += event.getValue();
            texts.add(text);
        }
    }
};

/**
The tests of DmxInstrumentBankPersistence, with their helpers.
*/
class DmxInstrumentBankPersistenceTest
{
  protected:
    enum { COUNT = GeneralMidi::PROGRAMS + DmxInstrumentBankPersistence::PERCUSSIONS };

    /**
    A GENMIDI lump with a header: the instrument i has the flags i % 8, its fine tuning and its fixed note are i,
    the bytes of its voices count from i, the offset of the notes of its first voice is -i and its name is "I" and
    i; the lump has size bytes, or all of them when size is negative
    */
    static ArrayList<unsigned char> lumpOf(const char *header, long size);

    static FmInstrumentBank *read(const ArrayList<unsigned char> &bytes);
};

ArrayList<unsigned char> DmxInstrumentBankPersistenceTest::lumpOf(const char *header, long size)
{
    long i;
    int voice;
    long k;
    ArrayList<unsigned char> bytes;
    for (i = 0; i < DmxInstrumentBankPersistence::HEADER_SIZE; i++)
    {
        bytes.add((unsigned char)(header[i]));
    }
    for (i = 0; i < COUNT; i++)
    {
        bytes.add((unsigned char)(i % 8));
        bytes.add(0);
        bytes.add((unsigned char)i);
        bytes.add((unsigned char)i);
        for (voice = 0; voice < 2; voice++)
        {
            for (k = 0; k < 14; k++)
            {
                bytes.add((unsigned char)((i + k) & 0xFF));
            }
            const int offset = voice == 0 ? -(int)i : 0;
            bytes.add((unsigned char)(offset & 0xFF));
            bytes.add((unsigned char)((offset >> 8) & 0xFF));
        }
    }
    for (i = 0; i < COUNT; i++)
    {
        String name("I");
        name += String::valueOf(i);
        for (k = 0; k < DmxInstrumentBankPersistence::NAME_SIZE; k++)
        {
            bytes.add((unsigned char)(k < name.length() ? name.charAt((int)k) : 0));
        }
    }
    while (size >= 0 && bytes.size() > size)
    {
        bytes.remove((long)bytes.size() - 1);
    }
    return bytes;
}

FmInstrumentBank *DmxInstrumentBankPersistenceTest::read(const ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), (int)bytes.size());
    String problem;
    FmInstrumentBank *bank = DmxInstrumentBankPersistence::importInstrumentBank(*in, bytes.size(), &problem);
    delete in;
    return bank;
}

TEST_F(DmxInstrumentBankPersistenceTest, ReadsTheInstrumentsTheirVoicesAndTheirNames)
{
    // Arrange
    const ArrayList<unsigned char> bytes = lumpOf("#OPL_II#", -1);

    // Action
    FmInstrumentBank *bank = read(bytes);

    // Assert: the program 5, with a fixed note, the program 2, without it, and the percussion of the key 37 (the
    // instrument 130), which has none either
    ASSERT_NE(NULL, bank);
    EXPECT_EQ(GeneralMidi::PROGRAMS, bank->getProgramCount());
    EXPECT_EQ(DmxInstrumentBankPersistence::PERCUSSIONS, bank->getPercussionCount());
    const FmInstrument &program = bank->getProgram(5);
    const FmVoice &voice = program.getFirstVoice();
    EXPECT_TRUE(program.hasFixedKey());
    EXPECT_TRUE(program.isDoubleVoice());
    EXPECT_EQ(5, program.getFixedKey());
    EXPECT_NEAR((5 - 128) / 64.0, program.getDetune(), 1.0e-9);
    EXPECT_EQ(5, OplRegisters::flagsOf(voice.getModulator()));
    EXPECT_EQ(6, OplRegisters::attackAndDecayOf(voice.getModulator()));
    EXPECT_EQ(7, OplRegisters::sustainAndReleaseOf(voice.getModulator()));
    EXPECT_EQ(0, OplRegisters::waveformOf(voice.getModulator()));
    EXPECT_EQ(10, OplRegisters::levelsOf(voice.getModulator()));
    EXPECT_EQ(11, OplRegisters::connectionOf(voice));
    EXPECT_EQ(0, OplRegisters::levelsOf(voice.getCarrier()));
    EXPECT_EQ(12, voice.getKeyOffset());
    EXPECT_STREQ("I5", program.getName().c_str());
    EXPECT_FALSE(bank->getProgram(2).hasFixedKey());
    EXPECT_FALSE(bank->getProgram(2).isDoubleVoice());
    EXPECT_EQ(10, bank->getProgram(2).getFirstVoice().getKeyOffset());
    EXPECT_EQ(12, bank->getProgram(2).getSecondVoice().getKeyOffset());
    EXPECT_TRUE(bank->hasPercussion(36));
    EXPECT_FALSE(bank->hasPercussion(34));
    EXPECT_FALSE(bank->hasPercussion(82));
    EXPECT_STREQ("I130", bank->getPercussion(37).getName().c_str());
    EXPECT_EQ(60, bank->getPercussion(37).getFixedKey());
    EXPECT_EQ(12 - 130, bank->getPercussion(37).getFirstVoice().getKeyOffset());
    delete bank;
}

TEST_F(DmxInstrumentBankPersistenceTest, DoesNotReadAnotherHeaderNorACutLump)
{
    // Arrange
    const ArrayList<unsigned char> other = lumpOf("#OPL_I#!", -1);
    const ArrayList<unsigned char> cut = lumpOf("#OPL_II#", lumpOf("#OPL_II#", -1).size() - 1);

    // Action
    FmInstrumentBank *fromOther = read(other);
    FmInstrumentBank *fromCut = read(cut);

    // Assert
    EXPECT_EQ(NULL, fromOther);
    EXPECT_EQ(NULL, fromCut);
}

TEST_F(DmxInstrumentBankPersistenceTest, TellsWhatEachFieldIs)
{
    // Arrange
    const ArrayList<unsigned char> bytes = lumpOf("#OPL_II#", -1);
    LabelTexts labels;
    String problem;
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), (int)bytes.size());
    MonitoredPersistenceElement *monitor = new MonitoredPersistenceElement(in, &labels);

    // Action
    delete DmxInstrumentBankPersistence::importInstrumentBank(*monitor, bytes.size(), &problem);

    // Assert: the instrument 0 has three fields, two voices of two operators of six registers with the feedback and
    // the offset, and the label of each voice and its own one
    const int count = 3 + 2 * (2 * 6 + 2) + 2 + 1;
    ASSERT_EQ(COUNT * count, labels.texts.size());
    EXPECT_STREQ("flags=0: one voice", labels.texts.get(0).c_str());
    EXPECT_STREQ("fineTuning=0: -200 cents in the second voice", labels.texts.get(1).c_str());
    EXPECT_STREQ("fixedNote=0: not used", labels.texts.get(2).c_str());
    EXPECT_STREQ("tremoloVibrato=0x00: factor 0.5, not held", labels.texts.get(3).c_str());
    EXPECT_STREQ("level=0x05: -3.75 dB", labels.texts.get(8).c_str());
    EXPECT_STREQ("feedback=0x06: the modulator moves the carrier, feedback 3", labels.texts.get(9).c_str());
    EXPECT_STREQ("level=0x0C: -9 dB, not used", labels.texts.get(15).c_str());
    EXPECT_STREQ("noteOffset=0 semitones", labels.texts.get(16).c_str());
    EXPECT_STREQ("voice=played", labels.texts.get(17).c_str());
    EXPECT_STREQ("voice=not played", labels.texts.get(32).c_str());
    EXPECT_STREQ("instrument=I0", labels.texts.get(33).c_str());
    EXPECT_STREQ("flags=5: two voices, fixed note", labels.texts.get(5 * count).c_str());
    EXPECT_STREQ("instrument=I130, percussion key 37", labels.texts.get(131 * count - 1).c_str());
    delete monitor;
    delete in;
}

VITRAL_TEST_MAIN()
