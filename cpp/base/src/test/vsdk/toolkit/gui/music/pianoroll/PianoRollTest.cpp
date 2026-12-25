#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/music/pianoroll/MidiPianoRollTracks.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRoll.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollController.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollListener.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollPart.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollTrack.h"
#include "vsdk/toolkit/media/music/FakeSoundDevice.h"
#include "vsdk/toolkit/media/music/MidiDeviceOutput.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiPlayer.h"
#include "vsdk/toolkit/media/music/MidiPlayerState.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiSynthesizer.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"
#include "vsdk/toolkit/render/music/PianoRollPainter.h"

namespace
{

class SilentSynthesizer : public MidiSynthesizer
{
  public:
    void reset(int) override
    {
    }

    void processEvent(const MidiEvent &) override
    {
    }

    void setChannelAudible(int, bool) override
    {
    }

    void render(short *, int, int) override
    {
    }
};

class LastPicked : public PianoRollListener
{
  public:
    int event;
    int requests;

    LastPicked() : event(-1), requests(0)
    {
    }

    void eventPicked(int inEvent) override
    {
        event = inEvent;
    }

    void outputsRequested() override
    {
        requests++;
    }
};

class WideText : public InputGizmo2DPainter::TextMeasurer
{
  public:
    int getTextWidth(const java::String &text, int fontSize) const override
    {
        return text.length() * fontSize / 2;
    }

    int getTextHeight(int fontSize) const override
    {
        return fontSize;
    }
};

/**
At 100 ticks in a second, 20 seconds: a guitar in the channel 1 with a volume that changes, and a drum in the 10
*/
MidiSequence sequence()
{
    MidiTrack track;
    track.addEvent(MidiEvent::ofChannel(0, MidiEventCommand::PROGRAM_CHANGE, 0, 30, 0));
    track.addEvent(MidiEvent::ofController(100, 0, MidiEventController::VOLUME, 90));
    track.addEvent(MidiEvent::ofChannel(200, MidiEventCommand::NOTE_ON, 0, 60, 100));
    track.addEvent(MidiEvent::ofChannel(300, MidiEventCommand::NOTE_OFF, 0, 60, 0));
    track.addEvent(MidiEvent::ofChannel(400, MidiEventCommand::NOTE_ON, 9, 38, 100));
    track.addEvent(MidiEvent::ofChannel(2000, MidiEventCommand::NOTE_OFF, 9, 38, 0));
    java::ArrayList<MidiTrack> tracks;
    tracks.add(track);
    return MidiSequence(MidiSequence::ONE_TRACK, 50, tracks);
}

PianoRoll rollOf(double width)
{
    PianoRoll roll(MidiPianoRollTracks::tracksOf(sequence()), 20.0, "D_TEST", 0.0);
    roll.reshape(width, 600.0);
    return roll;
}

MouseEvent mouseAt(double x, double y)
{
    MouseEvent e;
    e.setX(static_cast<int>(java::Math::round(x)));
    e.setY(static_cast<int>(java::Math::round(y)));
    e.setButton(MouseEvent::BUTTON1);
    return e;
}

void click(PianoRollController &controller, double x, double y)
{
    controller.processMousePressedEvent(mouseAt(x, y));
    controller.processMouseReleasedEvent(mouseAt(x, y));
}

void clickOn(PianoRollController &controller, PianoRollPartKind kind, int track)
{
    const PianoRollBox box = controller.getRoll().getBox(kind, track);
    click(controller, box.getX() + 0.5 * box.getWidth(), box.getY() + 0.5 * box.getHeight());
}

KeyEvent keyOf(int keycode)
{
    KeyEvent e;
    e.setKeycode(keycode);
    return e;
}

MouseEvent wheelAt(double x, double y, int clicks, int modifiers)
{
    MouseEvent e = mouseAt(x, y);
    e.setClicks(clicks);
    e.setModifiers(modifiers);
    return e;
}

/**
Where a key of the roll starts, along the keys
*/
double placeOfKey(const PianoRoll &roll, int key)
{
    const PianoRollBox box = roll.getKeyBox(key, roll.getNotesBox());
    return roll.isVertical() ? box.getX() : box.getY();
}

void expectPaintsInside(const PianoRoll &roll)
{
    Gizmo2DDrawList list;
    PianoRollPainter::paint(list, roll, WideText());
    bool inside = true;
    int polygons = 0;
    const java::ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    for (int i = 0; i < primitives.size(); i++)
    {
        const Gizmo2DDrawList::Primitive &primitive = primitives.get(i);
        if (primitive.getKind() != Gizmo2DDrawList::Kind::POLYGON)
        {
            continue;
        }
        polygons++;
        for (int k = 0; k < primitive.getNumberOfVertices(); k++)
        {
            inside = inside && primitive.getX(k) >= -1.0 && primitive.getX(k) <= roll.getWidth() + 1.0 &&
                     primitive.getY(k) >= -1.0 && primitive.getY(k) <= roll.getHeight() + 1.0;
        }
    }
    EXPECT_GT(polygons, 100);
    EXPECT_TRUE(inside);
}

} // namespace

TEST(PianoRollTest, MakesATrackOfEachChannel)
{
    // Action
    const java::ArrayList<PianoRollTrack> tracks = MidiPianoRollTracks::tracksOf(sequence());

    // Assert
    ASSERT_EQ(16, tracks.size());
    EXPECT_STREQ("Distortion Guitar", tracks.get(0).getName().c_str());
    EXPECT_EQ(1, tracks.get(0).getNumber());
    ASSERT_EQ(1, tracks.get(0).getNoteCount());
    EXPECT_NEAR(2.0, tracks.get(0).getNote(0).getStart(), 1.0e-9);
    EXPECT_NEAR(3.0, tracks.get(0).getNote(0).getEnd(), 1.0e-9);
    EXPECT_EQ(2, tracks.get(0).getNote(0).getEvent());
    EXPECT_EQ(2, tracks.get(0).getMarkerCount());
    EXPECT_EQ(100, tracks.get(0).getVolumeAt(0.5));
    EXPECT_EQ(90, tracks.get(0).getVolumeAt(1.0));
    EXPECT_TRUE(tracks.get(1).isEmpty());
    EXPECT_STREQ("Percussion", tracks.get(9).getName().c_str());
    EXPECT_STREQ("Acoustic Snare", tracks.get(9).getKeyName(38).c_str());
}

TEST(PianoRollTest, PlacesItsPartsWithoutOverlaps)
{
    // Arrange
    const PianoRoll wide = rollOf(1200.0);
    PianoRoll narrow = rollOf(250.0);

    // Action and assert: the strips fill the width, or scroll when they do not fit
    EXPECT_EQ(2, wide.getStripCount());
    EXPECT_NEAR(0.0, wide.getBox(PianoRollPartKind::MIXER_SCROLL, -1).getHeight(), 1.0e-9);
    EXPECT_GT(narrow.getBox(PianoRollPartKind::MIXER_SCROLL, -1).getHeight(), 0.0);
    narrow.moveMixer(1000.0);
    EXPECT_NEAR(250.0, narrow.getStripBox(9).getRight(), 1.0e-9);
    const PianoRollBox note = wide.getNoteBox(wide.getTrack(0).getNote(0));
    const PianoRollPart found = wide.findPart(note.getX() + 5.0, note.getY() + 0.5 * note.getHeight());
    EXPECT_TRUE(found.getKind() == PianoRollPartKind::NOTE);
    EXPECT_EQ(0, found.getTrack());
    EXPECT_NEAR(wide.getSecondSize(), note.getWidth(), 1.0e-9);
    EXPECT_EQ(60, wide.getKeyAt(note.getX(), note.getY() + 0.5 * note.getHeight()));
    EXPECT_TRUE(wide.findPart(-5.0, -5.0).getKind() == PianoRollPartKind::NONE);
}

TEST(PianoRollTest, ZoomsAroundTheSecondThatStays)
{
    // Arrange
    PianoRoll roll = rollOf(1200.0);
    roll.zoomTime(4.0, 0.0);
    roll.setFirstSecond(8.0);
    const double before = roll.getPlaceOf(10.0);

    // Action
    roll.zoomTime(1.5, 10.0);

    // Assert
    EXPECT_NEAR(before, roll.getPlaceOf(10.0), 1.0e-6);
    roll.fit();
    EXPECT_NEAR(0.0, roll.getFirstSecond(), 1.0e-9);
    EXPECT_NEAR(roll.getNotesBox().getWidth(), 20.0 * roll.getSecondSize(), 1.0e-6);
}

TEST(PianoRollTest, PlaysMixesAndPicksWithTheMouse)
{
    // Arrange
    SilentSynthesizer synthesizer;
    FakeSoundDevice device(true);
    MidiDeviceOutput output("test", synthesizer, device);
    MidiPlayer player(sequence(), output);
    PianoRoll roll = rollOf(1200.0);
    PianoRollController controller(roll, &player);
    LastPicked picked;
    controller.setListener(&picked);

    // Action and assert: play and pause
    clickOn(controller, PianoRollPartKind::PLAY, -1);
    EXPECT_TRUE(player.getState() == MidiPlayerState::PLAYING);
    EXPECT_TRUE(controller.isAnimated());
    device.play(52);
    controller.update();
    EXPECT_NEAR(1.0, roll.getPosition(), 0.03);
    clickOn(controller, PianoRollPartKind::PLAY, -1);
    EXPECT_TRUE(roll.isPaused());

    // The mixer
    clickOn(controller, PianoRollPartKind::VOLUME, 0);
    EXPECT_NEAR(63.5, player.getVolume(0), 1.0);
    clickOn(controller, PianoRollPartKind::VOLUME_VALUE, 0);
    EXPECT_EQ(MidiPlayer::OF_THE_SEQUENCE + 0, player.getVolume(0));
    clickOn(controller, PianoRollPartKind::SOLO, 9);
    EXPECT_FALSE(player.isAudible(0));
    EXPECT_TRUE(player.isAudible(9));
    clickOn(controller, PianoRollPartKind::MUTE, 9);
    EXPECT_FALSE(player.isAudible(9));

    // The tracks that are shown, and a note
    clickOn(controller, PianoRollPartKind::TRACK, 9);
    EXPECT_FALSE(roll.getTrack(9).isVisible());
    const PianoRollBox note = roll.getNoteBox(roll.getTrack(0).getNote(0));
    click(controller, note.getX() + 5.0, note.getY() + 0.5 * note.getHeight());
    EXPECT_EQ(2, picked.event);
    EXPECT_EQ(2, roll.getSelectedEvent());
    clickOn(controller, PianoRollPartKind::STOP, -1);
    EXPECT_TRUE(player.getState() == MidiPlayerState::STOPPED);
    controller.dispose();
}

TEST(PianoRollTest, PaintsInsideTheSurface)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);

    // Action / Assert
    expectPaintsInside(roll);
}

TEST(PianoRollTest, PaintsTheFallingNotesInsideTheSurface)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    roll.setVertical(true);
    roll.setPlayback(2.5, true, false);
    roll.setPointer(699.0, 1.0);
    roll.setHovered(PianoRollPart(PianoRollPartKind::KEYS, -1, 60));

    // Action / Assert
    expectPaintsInside(roll);
    EXPECT_STREQ("C4: Hi Bongo", roll.getPointerText().c_str());
}

TEST(PianoRollTest, TheCheckBoxChangesTheLayout)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    PianoRollController controller(roll, nullptr);

    // Action / Assert
    clickOn(controller, PianoRollPartKind::VERTICAL_LAYOUT, -1);
    EXPECT_TRUE(roll.isVertical());
    EXPECT_TRUE(roll.isFollowing());
    clickOn(controller, PianoRollPartKind::VERTICAL_LAYOUT, -1);
    EXPECT_FALSE(roll.isVertical());
}

TEST(PianoRollTest, TheNotesFallToTheirKeys)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    roll.setVertical(true);

    // Action
    roll.setPlayback(2.0, true, false);

    // Assert
    const PianoRollBox note = roll.getNoteBox(roll.getTrack(0).getNote(0));
    const PianoRollBox piano = roll.getBox(PianoRollPartKind::KEYS, -1);
    EXPECT_NEAR(piano.getY(), note.getBottom(), 1.0e-6);
    EXPECT_NEAR(roll.getSecondSize(), note.getHeight(), 1.0e-6);
    const PianoRollPart heard = roll.findPart(note.getX() + 0.5 * note.getWidth(), piano.getBottom() - 3.0);
    EXPECT_TRUE(heard.getKind() == PianoRollPartKind::KEYS);
    EXPECT_EQ(60, heard.getElement());
}

TEST(PianoRollTest, TheKeysOfThePianoDoNotOverlap)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    roll.setVertical(true);

    // Action / Assert
    for (int octave = 48; octave <= 60; octave += 12)
    {
        const int whites[] = {0, 2, 4, 5, 7, 9, 11, 12};
        for (int i = 0; i + 1 < 8; i++)
        {
            EXPECT_NEAR(roll.getPianoKeyBox(octave + whites[i]).getRight(),
                        roll.getPianoKeyBox(octave + whites[i + 1]).getX(), 1.0e-6);
        }
    }
    const PianoRollBox black = roll.getPianoKeyBox(61);
    EXPECT_EQ(61, roll.findPart(black.getX() + 0.5 * black.getWidth(), black.getY() + 3.0).getElement());
}

TEST(PianoRollTest, DraggingTheFallingNotesMovesTheMusic)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    roll.setVertical(true);
    PianoRollController controller(roll, nullptr);
    const int x = static_cast<int>(roll.getNotesBox().getX()) + 3;
    const int y = static_cast<int>(roll.getNotesBox().getY()) + 10;

    // Action
    controller.processMousePressedEvent(mouseAt(x, y));
    controller.processMouseDraggedEvent(mouseAt(x, y + 100.0));
    controller.processMouseReleasedEvent(mouseAt(x, y + 100.0));

    // Assert
    EXPECT_NEAR(100.0 / roll.getSecondSize(), roll.getPosition(), 1.0e-6);
    EXPECT_NEAR(roll.getPosition(), roll.getFirstSecond(), 1.0e-6);
    roll.moveThumb(PianoRollPartKind::TIME_SCROLL, 0.0);
    EXPECT_NEAR(20.0, roll.getFirstSecond(), 1.0e-6);
}

TEST(PianoRollTest, TheNameOfADrumIsShownOnlyBesideThePointer)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    PianoRollController controller(roll, nullptr);
    roll.setVertical(true);
    roll.setPlayback(4.0, false, false);
    const PianoRollBox drum = roll.getNoteBox(roll.getTrack(9).getNote(0));

    // Action / Assert
    EXPECT_STREQ("", roll.getPointerText().c_str());
    EXPECT_TRUE(controller.processMouseMovedEvent(mouseAt(drum.getX() + 3.0, drum.getBottom() - 10.0)));
    EXPECT_STREQ("Acoustic Snare", roll.getPointerText().c_str());
    EXPECT_TRUE(controller.processMouseExitedEvent());
    EXPECT_STREQ("", roll.getPointerText().c_str());
    roll.setVertical(false);
    roll.setHovered(PianoRollPart(PianoRollPartKind::NOTE, 9, 0));
    EXPECT_STREQ("", roll.getPointerText().c_str());
}

TEST(PianoRollTest, ASelectedEventIsSeenAmongTheFallingNotes)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    PianoRollController controller(roll, nullptr);
    roll.setVertical(true);
    roll.setPlayback(19.0, false, false);

    // Action
    controller.selectEvent(2);

    // Assert
    EXPECT_NEAR(roll.getPosition(), roll.getFirstSecond(), 1.0e-9);
    EXPECT_TRUE(roll.getNoteBox(roll.getTrack(0).getNote(0)).getBottom() > roll.getNotesBox().getY());
    EXPECT_TRUE(roll.getNoteBox(roll.getTrack(0).getNote(0)).getY() < roll.getNotesBox().getBottom());
}

TEST(PianoRollTest, AsksForTheOutputsAndGoesFromOneToAnother)
{
    // Arrange
    SilentSynthesizer synthesizer;
    FakeSoundDevice inner(true);
    FakeSoundDevice port(true);
    MidiDeviceOutput innerOutput("inner", synthesizer, inner);
    MidiDeviceOutput portOutput("port", synthesizer, port);
    MidiPlayer player(sequence(), innerOutput);
    PianoRoll roll = rollOf(1200.0);
    PianoRollController controller(roll, &player);
    LastPicked listener;
    controller.setListener(&listener);
    java::ArrayList<MidiOutput *> outputs;
    outputs.add(&innerOutput);
    java::ArrayList<MidiOutput *> all;
    all.add(&innerOutput);
    all.add(&portOutput);

    // Action and assert: with one output, the listener is asked for the other ones
    controller.setOutputs(outputs);
    EXPECT_STREQ("inner", roll.getOutputName().c_str());
    clickOn(controller, PianoRollPartKind::OUTPUT, -1);
    EXPECT_EQ(1, listener.requests);
    controller.refuseOutputs("not here");
    EXPECT_STREQ("not here", roll.describe(PianoRollPart(PianoRollPartKind::OUTPUT, -1, -1)).c_str());
    EXPECT_STREQ("not here", roll.describe(PianoRollPart(PianoRollPartKind::NONE, -1, -1)).c_str());
    EXPECT_STREQ("not here", roll.describe(PianoRollPart(PianoRollPartKind::MIXER, -1, -1)).c_str());
    EXPECT_FALSE(controller.hasMoreOutputs());
    controller.setOutputs(all);
    EXPECT_EQ(0, controller.getSelectedOutput());
    EXPECT_STREQ("port", controller.getOutputName(1).c_str());
    controller.playOrPause();
    clickOn(controller, PianoRollPartKind::OUTPUT, -1);
    EXPECT_STREQ("port", roll.getOutputName().c_str());
    EXPECT_FALSE(inner.isOpen());
    EXPECT_TRUE(port.isOpen());
    EXPECT_EQ(1, listener.requests);
    // After the last one, the listener is asked while it may know others, and then the first one comes
    controller.setMoreOutputs(true);
    clickOn(controller, PianoRollPartKind::OUTPUT, -1);
    EXPECT_EQ(2, listener.requests);
    EXPECT_STREQ("port", roll.getOutputName().c_str());
    controller.setMoreOutputs(false);
    clickOn(controller, PianoRollPartKind::OUTPUT, -1);
    EXPECT_STREQ("inner", roll.getOutputName().c_str());
    clickOn(controller, PianoRollPartKind::OUTPUT, -1);
    EXPECT_EQ(2, listener.requests);
    // The port is disconnected
    controller.setOutputs(outputs);
    EXPECT_STREQ("inner", roll.getOutputName().c_str());
    EXPECT_TRUE(inner.isOpen());
    controller.dispose();
}

TEST(PianoRollTest, TheOutputGoesToASecondRowInANarrowRoll)
{
    // Arrange
    PianoRoll wide = rollOf(1200.0);
    PianoRoll narrow = rollOf(590.0);

    // Action
    wide.setOutputName("inner");
    narrow.setOutputName("inner");
    const PianoRollBox outputOfTheWide = wide.getBox(PianoRollPartKind::OUTPUT, -1);
    const PianoRollBox outputOfTheNarrow = narrow.getBox(PianoRollPartKind::OUTPUT, -1);

    // Assert
    EXPECT_NEAR(wide.getBox(PianoRollPartKind::PLAY, -1).getY(), outputOfTheWide.getY(), 1.0e-9);
    EXPECT_NEAR(narrow.getBox(PianoRollPartKind::PLAY, -1).getY() + PianoRoll::ROLL_BAR_HEIGHT,
                outputOfTheNarrow.getY(), 1.0e-9);
    EXPECT_TRUE(outputOfTheNarrow.getRight() < narrow.getWidth());
    EXPECT_NEAR(narrow.getRollBarBox().getBottom() + PianoRoll::RULER_HEIGHT, narrow.getNotesBox().getY(), 1.0e-9);
}

TEST(PianoRollTest, TheKeyboardPlaysAndMovesTheMusicInTheHorizontalLayout)
{
    // Arrange: a zoom that shows less than five seconds
    SilentSynthesizer synthesizer;
    FakeSoundDevice device(true);
    MidiDeviceOutput output("test", synthesizer, device);
    MidiPlayer player(sequence(), output);
    PianoRoll roll = rollOf(1200.0);
    PianoRollController controller(roll, &player);
    roll.zoomTime(4.0, 0.0);
    const double key = placeOfKey(roll, 60);

    // Action and assert: play and pause
    EXPECT_TRUE(controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_SPACE)));
    EXPECT_TRUE(player.getState() == MidiPlayerState::PLAYING);
    EXPECT_TRUE(controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_SPACE)));
    EXPECT_TRUE(player.getState() == MidiPlayerState::PAUSED);

    // A second forward and backward, which are always seen
    EXPECT_TRUE(controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_RIGHT)));
    EXPECT_NEAR(1.0, roll.getPosition(), 0.03);
    EXPECT_NEAR(0.0, roll.getFirstSecond(), 1.0e-9);
    roll.setFirstSecond(8.0);
    click(controller, roll.getPlaceOf(10.0), roll.getBox(PianoRollPartKind::RULER, -1).getY() + 5.0);
    roll.setFirstSecond(0.0);
    EXPECT_TRUE(controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_LEFT)));
    EXPECT_NEAR(9.0, roll.getPosition(), 0.03);
    EXPECT_NEAR(roll.getPosition() - 0.5 * roll.getTimeSpan(), roll.getFirstSecond(), 1.0e-6);

    // The keys, up and down
    EXPECT_TRUE(controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_UP)));
    EXPECT_NEAR(key + 40.0, placeOfKey(roll, 60), 1.0e-6);
    EXPECT_TRUE(controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_DOWN)));
    EXPECT_NEAR(key, placeOfKey(roll, 60), 1.0e-6);

    // The zoom, and the start
    const double size = roll.getSecondSize();
    EXPECT_TRUE(controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_EQUALS)));
    EXPECT_NEAR(1.25 * size, roll.getSecondSize(), 1.0e-6);
    EXPECT_TRUE(controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_MINUS)));
    EXPECT_NEAR(size, roll.getSecondSize(), 1.0e-6);
    EXPECT_TRUE(controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_HOME)));
    EXPECT_TRUE(player.getState() == MidiPlayerState::STOPPED);
    EXPECT_NEAR(0.0, roll.getPosition(), 1.0e-9);
    EXPECT_NEAR(0.0, roll.getFirstSecond(), 1.0e-9);
    EXPECT_FALSE(controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_ESC)));
    controller.dispose();
}

TEST(PianoRollTest, TheArrowsFollowTheVerticalLayout)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    PianoRollController controller(roll, nullptr);
    roll.setVertical(true);
    const double key = placeOfKey(roll, 60);

    // Action and assert: the time goes up
    EXPECT_TRUE(controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_UP)));
    EXPECT_TRUE(controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_UP)));
    EXPECT_NEAR(2.0, roll.getPosition(), 1.0e-9);
    EXPECT_TRUE(controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_DOWN)));
    EXPECT_NEAR(1.0, roll.getPosition(), 1.0e-9);
    EXPECT_NEAR(1.0, roll.getFirstSecond(), 1.0e-9);

    // The keys go to the sides
    EXPECT_TRUE(controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_LEFT)));
    EXPECT_NEAR(key + 40.0, placeOfKey(roll, 60), 1.0e-6);
    EXPECT_TRUE(controller.processKeyPressedEvent(keyOf(KeyEvent::KEY_RIGHT)));
    EXPECT_NEAR(key, placeOfKey(roll, 60), 1.0e-6);
}

TEST(PianoRollTest, WithoutAPlayerNothingSounds)
{
    // Arrange
    PianoRoll roll = rollOf(1200.0);
    PianoRollController controller(roll, nullptr);
    roll.setOutputName("inner");

    // Action
    controller.playOrPause();
    controller.selectOutput(0);
    clickOn(controller, PianoRollPartKind::OUTPUT, -1);
    controller.requestOutputs();
    click(controller, roll.getPlaceOf(5.0), roll.getBox(PianoRollPartKind::RULER, -1).getY() + 5.0);
    controller.update();
    clickOn(controller, PianoRollPartKind::STOP, -1);
    controller.dispose();
    clickOn(controller, PianoRollPartKind::VOLUME, 0);
    clickOn(controller, PianoRollPartKind::PAN, 0);
    clickOn(controller, PianoRollPartKind::SOLO, 0);

    // Assert: the mixer still keeps what is chosen
    EXPECT_FALSE(controller.isAnimated());
    EXPECT_FALSE(roll.isPlaying());
    EXPECT_NEAR(0.0, roll.getPosition(), 1.0e-9);
    EXPECT_EQ(0, controller.getOutputCount());
    EXPECT_EQ(-1, controller.getSelectedOutput());
    EXPECT_NEAR(63.5, roll.getTrack(0).getVolume(), 1.0);
    EXPECT_NEAR(63.5, roll.getTrack(0).getPan(), 1.0);
    EXPECT_FALSE(roll.isAudible(9));
}

TEST(PianoRollTest, TheWheelZoomsAndScrollsWhatIsUnderIt)
{
    // Arrange
    PianoRoll roll = rollOf(1200.0);
    PianoRollController controller(roll, nullptr);
    const PianoRollBox notes = roll.getNotesBox();
    const double x = notes.getX() + 500.0;
    const double y = notes.getY() + 200.0;

    // Action and assert: over the notes, the time that is under the pointer stays
    const double second = roll.getSecondAt(x, y);
    const double secondSize = roll.getSecondSize();
    EXPECT_FALSE(controller.processMouseWheelEvent(wheelAt(x, y, 0, 0)));
    EXPECT_TRUE(controller.processMouseWheelEvent(wheelAt(x, y, -1, 0)));
    EXPECT_NEAR(1.25 * secondSize, roll.getSecondSize(), 1.0e-6);
    EXPECT_NEAR(second, roll.getSecondAt(x, y), 1.0e-6);

    // With Ctrl, the keys, as over the piano
    const double keySize = roll.getKeySize();
    const int key = roll.getKeyAt(x, y);
    EXPECT_TRUE(controller.processMouseWheelEvent(wheelAt(x, y, -1, MouseEvent::CTRL_DOWN_MASK)));
    EXPECT_NEAR(1.25 * keySize, roll.getKeySize(), 1.0e-6);
    EXPECT_EQ(key, roll.getKeyAt(x, y));
    EXPECT_TRUE(controller.processMouseWheelEvent(wheelAt(5.0, y, 1, 0)));
    EXPECT_NEAR(keySize, roll.getKeySize(), 1.0e-6);

    // The bar of the keys, and the ruler
    const double place = placeOfKey(roll, 60);
    EXPECT_TRUE(controller.processMouseWheelEvent(wheelAt(notes.getRight() + 5.0, y, 1, 0)));
    EXPECT_NEAR(place - 60.0, placeOfKey(roll, 60), 1.0e-6);
    const double first = roll.getFirstSecond();
    EXPECT_TRUE(controller.processMouseWheelEvent(wheelAt(x, notes.getY() - 5.0, 1, 0)));
    EXPECT_NEAR(first + 60.0 / roll.getSecondSize(), roll.getFirstSecond(), 1.0e-6);

    // Not over the bar of the tracks
    EXPECT_FALSE(controller.processMouseWheelEvent(wheelAt(700.0, 10.0, 1, 0)));
}

TEST(PianoRollTest, TheWheelMovesTheMixerThatDoesNotFit)
{
    // Arrange
    PianoRoll roll = rollOf(250.0);
    PianoRollController controller(roll, nullptr);
    const double y = roll.getMixerPanelBox().getY() + 3.0;

    // Action and assert
    EXPECT_TRUE(controller.processMouseWheelEvent(wheelAt(3.0, y, 1, 0)));
    EXPECT_NEAR(-60.0, roll.getStripBox(0).getX(), 1.0e-9);
    EXPECT_TRUE(controller.processSidewaysWheel(y, -20.0));
    EXPECT_NEAR(-40.0, roll.getStripBox(0).getX(), 1.0e-9);
}

TEST(PianoRollTest, TheSidewaysWheelMovesTheTimeOrTheKeys)
{
    // Arrange: the horizontal layout follows the music
    PianoRoll roll = rollOf(700.0);
    PianoRollController controller(roll, nullptr);
    roll.zoomTime(4.0, 0.0);
    roll.setPlayback(10.0, true, false);
    const double first = roll.getFirstSecond();
    const double y = roll.getNotesBox().getY() + 50.0;

    // Action and assert: until the user takes the time
    EXPECT_TRUE(roll.isFollowing());
    EXPECT_TRUE(controller.processSidewaysWheel(y, 30.0));
    EXPECT_FALSE(roll.isFollowing());
    EXPECT_NEAR(first + 30.0 / roll.getSecondSize(), roll.getFirstSecond(), 1.0e-6);

    // The vertical one has the keys at the sides, and its ruler goes up
    roll.setPlayback(10.0, false, false);
    roll.setVertical(true);
    const double key = placeOfKey(roll, 60);
    EXPECT_TRUE(controller.processSidewaysWheel(roll.getNotesBox().getY() + 50.0, 30.0));
    EXPECT_NEAR(key - 30.0, placeOfKey(roll, 60), 1.0e-6);
    EXPECT_TRUE(controller.processMouseWheelEvent(wheelAt(5.0, roll.getNotesBox().getY() + 50.0, -1, 0)));
    EXPECT_NEAR(10.0 + 60.0 / roll.getSecondSize(), roll.getPosition(), 1.0e-6);
}

TEST(PianoRollTest, TheButtonsShowZoomFitAndFollow)
{
    // Arrange
    PianoRoll roll = rollOf(1200.0);
    PianoRollController controller(roll, nullptr);

    // Action and assert: the empty tracks are never shown
    clickOn(controller, PianoRollPartKind::SHOW_NONE, -1);
    EXPECT_FALSE(roll.getTrack(0).isVisible());
    EXPECT_FALSE(roll.getTrack(9).isVisible());
    clickOn(controller, PianoRollPartKind::SHOW_ALL, -1);
    EXPECT_TRUE(roll.getTrack(0).isVisible());
    EXPECT_FALSE(roll.getTrack(1).isVisible());
    EXPECT_TRUE(roll.getTrack(9).isVisible());

    // The zooms are the inverse of each other
    const double secondSize = roll.getSecondSize();
    const double keySize = roll.getKeySize();
    clickOn(controller, PianoRollPartKind::TIME_ZOOM_IN, -1);
    EXPECT_NEAR(1.25 * secondSize, roll.getSecondSize(), 1.0e-6);
    clickOn(controller, PianoRollPartKind::TIME_ZOOM_OUT, -1);
    EXPECT_NEAR(secondSize, roll.getSecondSize(), 1.0e-6);
    clickOn(controller, PianoRollPartKind::KEY_ZOOM_IN, -1);
    EXPECT_NEAR(1.25 * keySize, roll.getKeySize(), 1.0e-6);
    clickOn(controller, PianoRollPartKind::KEY_ZOOM_OUT, -1);
    EXPECT_NEAR(keySize, roll.getKeySize(), 1.0e-6);

    // Without the music in the view, the middle of it stays
    roll.zoomTime(4.0, 0.0);
    roll.setFirstSecond(10.0);
    const double middle = 10.0 + 0.5 * roll.getTimeSpan();
    clickOn(controller, PianoRollPartKind::TIME_ZOOM_IN, -1);
    EXPECT_NEAR(middle, roll.getFirstSecond() + 0.5 * roll.getTimeSpan(), 1.0e-6);
    clickOn(controller, PianoRollPartKind::FIT, -1);
    EXPECT_NEAR(roll.getNotesBox().getWidth(), 20.0 * roll.getSecondSize(), 1.0e-6);

    // The falling notes always follow the music
    clickOn(controller, PianoRollPartKind::FOLLOW, -1);
    EXPECT_FALSE(roll.isFollowing());
    clickOn(controller, PianoRollPartKind::FOLLOW, -1);
    EXPECT_TRUE(roll.isFollowing());
    roll.setVertical(true);
    clickOn(controller, PianoRollPartKind::FOLLOW, -1);
    roll.setVertical(false);
    EXPECT_TRUE(roll.isFollowing());
}

TEST(PianoRollTest, TheSlidersFollowThePointer)
{
    // Arrange
    SilentSynthesizer synthesizer;
    FakeSoundDevice device(true);
    MidiDeviceOutput output("test", synthesizer, device);
    MidiPlayer player(sequence(), output);
    PianoRoll roll = rollOf(1200.0);
    PianoRollController controller(roll, &player);
    const PianoRollBox pan = roll.getBox(PianoRollPartKind::PAN, 9);
    const PianoRollBox volume = roll.getBox(PianoRollPartKind::VOLUME, 0);

    // Action and assert: out of the slider is its end
    controller.processMousePressedEvent(mouseAt(pan.getX() + 3.0, pan.getY() + 5.0));
    EXPECT_TRUE(controller.processMouseDraggedEvent(mouseAt(pan.getRight() + 50.0, 500.0)));
    EXPECT_TRUE(controller.processMouseReleasedEvent(mouseAt(pan.getRight() + 50.0, 500.0)));
    EXPECT_EQ(127, player.getPan(9));
    EXPECT_EQ(127, roll.getTrack(9).getPan());
    controller.processMousePressedEvent(mouseAt(volume.getX() + 30.0, volume.getY() + 5.0));
    EXPECT_TRUE(controller.processMouseDraggedEvent(mouseAt(volume.getX() - 50.0, volume.getY() + 5.0)));
    controller.processMouseReleasedEvent(mouseAt(volume.getX() - 50.0, volume.getY() + 5.0));
    EXPECT_EQ(0, player.getVolume(0));

    // The value goes back to the music
    clickOn(controller, PianoRollPartKind::PAN_VALUE, 9);
    EXPECT_EQ(PianoRollTrack::OF_THE_MUSIC + 0, roll.getTrack(9).getPan());
    EXPECT_EQ(MidiPlayer::OF_THE_SEQUENCE + 0, player.getPan(9));
    controller.dispose();
}

TEST(PianoRollTest, DraggingTheRulerHoldsTheMusic)
{
    // Arrange
    SilentSynthesizer synthesizer;
    FakeSoundDevice device(true);
    MidiDeviceOutput output("test", synthesizer, device);
    MidiPlayer player(sequence(), output);
    PianoRoll roll = rollOf(1200.0);
    PianoRollController controller(roll, &player);
    const double y = roll.getBox(PianoRollPartKind::RULER, -1).getY() + 5.0;
    controller.playOrPause();

    // Action and assert
    controller.processMousePressedEvent(mouseAt(roll.getPlaceOf(5.0), y));
    EXPECT_TRUE(player.getState() == MidiPlayerState::PAUSED);
    EXPECT_NEAR(5.0, roll.getPosition(), 0.05);
    EXPECT_TRUE(controller.processMouseDraggedEvent(mouseAt(roll.getPlaceOf(6.0), y)));
    EXPECT_NEAR(6.0, roll.getPosition(), 0.05);
    EXPECT_TRUE(player.getState() == MidiPlayerState::PAUSED);
    controller.processMouseReleasedEvent(mouseAt(roll.getPlaceOf(6.0), y));
    EXPECT_TRUE(player.getState() == MidiPlayerState::PLAYING);
    EXPECT_NEAR(6.0, roll.getPosition(), 0.05);
    controller.dispose();
}

TEST(PianoRollTest, TheVerticalRulerIsClickedOrDragged)
{
    // Arrange
    PianoRoll roll = rollOf(700.0);
    PianoRollController controller(roll, nullptr);
    roll.setVertical(true);
    const double bottom = roll.getNotesBox().getBottom();

    // Action and assert: a click goes to its second, and a drag moves the notes with it
    click(controller, 5.0, bottom - 2.0 * roll.getSecondSize());
    EXPECT_NEAR(2.0, roll.getPosition(), 0.5 / roll.getSecondSize());
    const double before = roll.getPosition();
    controller.processMousePressedEvent(mouseAt(5.0, bottom - 200.0));
    controller.processMouseDraggedEvent(mouseAt(5.0, bottom - 160.0));
    controller.processMouseDraggedEvent(mouseAt(5.0, bottom - 140.0));
    controller.processMouseReleasedEvent(mouseAt(5.0, bottom - 140.0));
    EXPECT_NEAR(before + 60.0 / roll.getSecondSize(), roll.getPosition(), 1.0e-6);
}

TEST(PianoRollTest, DraggingTheHorizontalNotesStopsFollowing)
{
    // Arrange
    PianoRoll roll = rollOf(1200.0);
    PianoRollController controller(roll, nullptr);
    LastPicked picked;
    controller.setListener(&picked);
    roll.zoomTime(4.0, 0.0);
    roll.setPlayback(10.0, true, false);
    const double first = roll.getFirstSecond();
    const double x = roll.getNotesBox().getX() + 500.0;
    const double y = roll.getNotesBox().getY() + 100.0;

    // Action and assert: a small motion is still a click
    controller.processMousePressedEvent(mouseAt(x, y));
    EXPECT_TRUE(controller.processMouseDraggedEvent(mouseAt(x - 3.0, y)));
    EXPECT_NEAR(first, roll.getFirstSecond(), 1.0e-9);
    EXPECT_TRUE(roll.isFollowing());
    controller.processMouseDraggedEvent(mouseAt(x - 100.0, y));
    EXPECT_FALSE(roll.isFollowing());
    controller.processMouseDraggedEvent(mouseAt(x - 120.0, y));
    EXPECT_NEAR(first + 120.0 / roll.getSecondSize(), roll.getFirstSecond(), 1.0e-6);
    EXPECT_TRUE(controller.processMouseReleasedEvent(mouseAt(x - 120.0, y)));
    EXPECT_EQ(-1, picked.event);
    EXPECT_NEAR(x - 120.0, roll.getPointerX(), 1.0);

    // What was released, another button and a button of the bar are not dragged
    EXPECT_FALSE(controller.processMouseDraggedEvent(mouseAt(x, y)));
    EXPECT_FALSE(controller.processMouseReleasedEvent(mouseAt(x, y)));
    MouseEvent right = mouseAt(x, y);
    right.setButton(MouseEvent::BUTTON3);
    EXPECT_FALSE(controller.processMousePressedEvent(right));
    const PianoRollBox play = roll.getBox(PianoRollPartKind::PLAY, -1);
    controller.processMousePressedEvent(mouseAt(play.getX() + 5.0, play.getY() + 5.0));
    EXPECT_FALSE(controller.processMouseDraggedEvent(mouseAt(x, y)));
}

TEST(PianoRollTest, TheThumbsReachTheEnds)
{
    // Arrange
    PianoRoll roll = rollOf(1200.0);
    PianoRollController controller(roll, nullptr);
    roll.zoomTime(4.0, 0.0);
    const PianoRollBox time = roll.getBox(PianoRollPartKind::TIME_SCROLL, -1);
    const PianoRollBox keys = roll.getBox(PianoRollPartKind::KEY_SCROLL, -1);
    const PianoRollBox thumb = roll.getThumbBox(PianoRollPartKind::KEY_SCROLL);
    const double y = time.getY() + 5.0;

    // Action and assert: a press out of the thumb brings its middle
    controller.processMousePressedEvent(mouseAt(time.getX() + 0.5 * time.getWidth(), y));
    const PianoRollBox moved = roll.getThumbBox(PianoRollPartKind::TIME_SCROLL);
    EXPECT_NEAR(time.getX() + 0.5 * time.getWidth(), moved.getX() + 0.5 * moved.getWidth(), 1.0);
    controller.processMouseDraggedEvent(mouseAt(time.getRight() + 500.0, y));
    EXPECT_NEAR(20.0, roll.getFirstSecond() + roll.getTimeSpan(), 1.0e-6);
    controller.processMouseReleasedEvent(mouseAt(time.getRight() + 500.0, y));

    // A press in the thumb does not move it
    const double before = placeOfKey(roll, 60);
    const double x = keys.getX() + 5.0;
    controller.processMousePressedEvent(mouseAt(x, thumb.getY() + 5.0));
    EXPECT_NEAR(before, placeOfKey(roll, 60), 1.0e-6);
    controller.processMouseDraggedEvent(mouseAt(x, 0.0));
    EXPECT_EQ(127, roll.getHighestKey());
    controller.processMouseDraggedEvent(mouseAt(x, 5000.0));
    EXPECT_EQ(0, roll.getLowestKey());
}

TEST(PianoRollTest, TheMixerAndTheKeysAreDragged)
{
    // Arrange
    PianoRoll narrow = rollOf(250.0);
    PianoRollController ofTheNarrow(narrow, nullptr);
    PianoRoll roll = rollOf(700.0);
    PianoRollController controller(roll, nullptr);
    const double y = narrow.getMixerPanelBox().getY() + 3.0;
    const PianoRollBox scroll = narrow.getBox(PianoRollPartKind::MIXER_SCROLL, -1);

    // Action and assert: the strips go with the pointer
    ofTheNarrow.processMousePressedEvent(mouseAt(100.0, y));
    EXPECT_TRUE(ofTheNarrow.processMouseDraggedEvent(mouseAt(60.0, y)));
    ofTheNarrow.processMouseReleasedEvent(mouseAt(60.0, y));
    EXPECT_NEAR(-40.0, narrow.getStripBox(0).getX(), 1.0e-9);
    ofTheNarrow.processMousePressedEvent(mouseAt(100.0, scroll.getY() + 5.0));
    ofTheNarrow.processMouseDraggedEvent(mouseAt(1000.0, scroll.getY() + 5.0));
    EXPECT_NEAR(250.0, narrow.getStripBox(9).getRight(), 1.0e-9);

    // The keys, in both layouts
    const double key = placeOfKey(roll, 60);
    const double middle = roll.getNotesBox().getY() + 100.0;
    controller.processMousePressedEvent(mouseAt(5.0, middle));
    EXPECT_TRUE(controller.processMouseDraggedEvent(mouseAt(5.0, middle + 20.0)));
    controller.processMouseReleasedEvent(mouseAt(5.0, middle + 20.0));
    EXPECT_NEAR(key + 20.0, placeOfKey(roll, 60), 1.0e-6);
    roll.setVertical(true);
    const double falling = placeOfKey(roll, 60);
    const double piano = roll.getBox(PianoRollPartKind::KEYS, -1).getY() + 5.0;
    controller.processMousePressedEvent(mouseAt(300.0, piano));
    controller.processMouseDraggedEvent(mouseAt(320.0, piano));
    EXPECT_NEAR(falling + 20.0, placeOfKey(roll, 60), 1.0e-6);
}

TEST(PianoRollTest, AMarkerIsPickedAndSelected)
{
    // Arrange
    PianoRoll roll = rollOf(1200.0);
    PianoRollController controller(roll, nullptr);
    LastPicked picked;
    controller.setListener(&picked);
    const double y = roll.getBox(PianoRollPartKind::MARKERS, -1).getY() + 5.0;

    // Action and assert: the change of the volume, and a place without markers
    click(controller, roll.getPlaceOf(1.0) + 2.0, y);
    EXPECT_EQ(1, picked.event);
    EXPECT_EQ(1, roll.getSelectedEvent());
    EXPECT_TRUE(roll.findPart(roll.getPlaceOf(1.5), y).getKind() == PianoRollPartKind::MARKERS);

    // It is shown again when it is selected
    roll.showAll(false);
    EXPECT_TRUE(roll.findPart(roll.getPlaceOf(1.0), y).getKind() == PianoRollPartKind::MARKERS);
    roll.zoomTime(4.0, 0.0);
    roll.setFirstSecond(10.0);
    controller.selectEvent(1);
    EXPECT_TRUE(roll.getTrack(0).isVisible());
    EXPECT_FALSE(roll.getTrack(9).isVisible());
    EXPECT_NEAR(0.0, roll.getFirstSecond(), 1.0e-9);

    // A note is shown in the middle of the keys, and an event without a part does not move the view
    roll.moveNotes(0.0, 100000.0);
    EXPECT_EQ(127, roll.getHighestKey());
    controller.selectEvent(2);
    EXPECT_NEAR(roll.getNotesBox().getY() + 0.5 * roll.getNotesBox().getHeight(), placeOfKey(roll, 60), 1.0e-6);
    controller.selectEvent(99);
    EXPECT_EQ(99, roll.getSelectedEvent());
    EXPECT_NEAR(0.0, roll.getFirstSecond(), 1.0e-9);
}

TEST(PianoRollTest, WithoutNotesItFitsTheMiddleOfThePiano)
{
    // Arrange
    PianoRoll roll = rollOf(1200.0);
    roll.showAll(false);

    // Action
    roll.fit();

    // Assert: from C2 to C6, around C4
    EXPECT_TRUE(roll.getLowestKey() <= 36);
    EXPECT_TRUE(roll.getHighestKey() >= 84);
    EXPECT_NEAR(roll.getNotesBox().getY() + 0.5 * roll.getNotesBox().getHeight(),
                placeOfKey(roll, 60) + 0.5 * roll.getKeySize(), 1.0e-6);
}

TEST(PianoRollTest, TheNoteUnderAPointerThatDoesNotMoveIsHovered)
{
    // Arrange: the pointer over the place where the C4 falls
    SilentSynthesizer synthesizer;
    FakeSoundDevice device(true);
    MidiDeviceOutput output("test", synthesizer, device);
    MidiPlayer player(sequence(), output);
    PianoRoll roll = rollOf(700.0);
    PianoRollController controller(roll, &player);
    roll.setVertical(true);
    const PianoRollBox notes = roll.getNotesBox();
    controller.processMouseMovedEvent(
        mouseAt(placeOfKey(roll, 60) + 0.5 * roll.getKeySize(), notes.getBottom() - 5.0));
    EXPECT_TRUE(roll.getHovered().getKind() == PianoRollPartKind::NOTES);

    // Action: two seconds and a half
    controller.playOrPause();
    device.play(130);
    controller.update();

    // Assert
    EXPECT_TRUE(roll.getHovered().getKind() == PianoRollPartKind::NOTE);
    EXPECT_EQ(0, roll.getHovered().getTrack());
    EXPECT_STREQ("C4", roll.getPointerText().c_str());
    controller.dispose();
}

TEST(PianoRollTest, DescribesItsParts)
{
    // Arrange
    PianoRoll roll = rollOf(1200.0);
    roll.setOutputName("inner");
    const PianoRollPartKind buttons[] = {PianoRollPartKind::SHOW_ALL, PianoRollPartKind::SHOW_NONE,
                                         PianoRollPartKind::FIT,      PianoRollPartKind::FOLLOW,
                                         PianoRollPartKind::RULER,    PianoRollPartKind::VERTICAL_LAYOUT,
                                         PianoRollPartKind::OUTPUT};
    const char *const texts[] = {"show every channel of the music",
                                 "show no channel",
                                 "show the whole music",
                                 "move the roll with the music while it plays",
                                 "go to a moment of the music",
                                 "show the notes falling to the piano",
                                 "heard in inner: click for another output"};
    const PianoRollPartKind parts[] = {PianoRollPartKind::MUTE, PianoRollPartKind::SOLO,
                                       PianoRollPartKind::VOLUME_VALUE, PianoRollPartKind::PAN_VALUE,
                                       PianoRollPartKind::TRACK, PianoRollPartKind::VOLUME};
    const char *const ofTheParts[] = {"mute channel 1",
                                      "hear only channel 1",
                                      "follow the volume of the music in channel 1",
                                      "follow the pan of the music in channel 1",
                                      "hide channel 1: Distortion Guitar",
                                      "channel 1: Distortion Guitar"};

    // Action / Assert
    for (int i = 0; i < 7; i++)
    {
        EXPECT_STREQ(texts[i], roll.describe(PianoRollPart(buttons[i], -1, -1)).c_str());
    }
    for (int i = 0; i < 6; i++)
    {
        EXPECT_STREQ(ofTheParts[i], roll.describe(PianoRollPart(parts[i], 0, -1)).c_str());
    }
    EXPECT_STREQ("channel 1: C4, velocity 100, at 0:02.00, for 0:01.00",
                 roll.describe(PianoRollPart(PianoRollPartKind::NOTE, 0, 0)).c_str());
    EXPECT_STREQ("channel 10: Acoustic Snare, velocity 100, at 0:04.00, for 0:16.00",
                 roll.describe(PianoRollPart(PianoRollPartKind::NOTE, 9, 0)).c_str());
    EXPECT_TRUE(roll.describe(PianoRollPart(PianoRollPartKind::MARKER, 0, 1)).endsWith(", at 0:01.00"));
    roll.showAll(false);
    EXPECT_STREQ("show channel 1: Distortion Guitar",
                 roll.describe(PianoRollPart(PianoRollPartKind::TRACK, 0, -1)).c_str());
    roll.setVertical(true);
    EXPECT_STREQ("the notes that fall always follow the music",
                 roll.describe(PianoRollPart(PianoRollPartKind::FOLLOW, -1, -1)).c_str());
    EXPECT_STREQ("show the piano at the left",
                 roll.describe(PianoRollPart(PianoRollPartKind::VERTICAL_LAYOUT, -1, -1)).c_str());
}
