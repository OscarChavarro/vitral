#ifndef __VSDK_FM_INSTRUMENT_VIEW__
#define __VSDK_FM_INSTRUMENT_VIEW__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/gui/music/PianoKeyboard.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewPart.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewPartKind.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentSection.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoiceMonitor.h"

class FmInstrument;
class FmInstrumentBank;
class FmVoice;

/**
The state of a view that shows how an instrument of FM synthesis works and plays it. It has two halves:
- the upper one has a list of the instruments of a bank, the programs or the percussion, and the diagram of a voice of
  the one chosen: its modulator and its carrier, each one with its wave, its envelope and its registers, how the first
  one moves its own phase and the one of the second one, and the wave that they make. While a note plays, the waves are
  the ones of that moment of their envelopes.
- the lower one has the wave of what is heard, and under it the piano that plays it.

It decides where everything is, in pixels from the upper left corner of the surface, and what is under a point, and
knows nothing about how the sound is made or how it is drawn: `FmInstrumentViewController` takes the events of the user
to it, and `FmInstrumentViewPainter` gives what to draw.

C++ port of Java's `vsdk.toolkit.gui.music.fmsynthesis.FmInstrumentView`.
C++ port note: the bank is not owned. The wave is out of the object, since both do not fit in a segment of the memory
of DOS, and the view can not be copied.
*/
class FmInstrumentView
{
  public:
    static const double BAR_HEIGHT;
    static const double ROW_HEIGHT;
    static const double SCROLL_SIZE;
    static const double GAP;
    static const double TITLE_HEIGHT;
    /// The height of the register of an operator, or of a text of the sound
    static const double FIELD_HEIGHT;
    /// The seconds that the envelopes are drawn with the key pressed, and after it is released
    static const double PRESSED_SECONDS;
    static const double RELEASED_SECONDS;
    /// The samples of the wave of what is heard that are taken, and the ones that are drawn
    enum { WAVE_SAMPLES = 4096 };
    enum { SHOWN_SAMPLES = 2048 };
    /// The key whose waves and envelopes are seen before any other one is played
    enum { FIRST_KEY = 60 };

  private:
    const FmInstrumentBank &bank;
    String title;
    double width;
    double height;
    int instrumentIndex;
    int voiceIndex;
    FmInstrumentPart selected;
    FmInstrumentViewPart hovered;
    /// The first instrument seen in the list, among the programs or the percussions
    int firstRow;
    BOOLEAN revealing;
    /// The C that the first key of the keyboard of the computer plays
    int typingOctave;
    BOOLEAN sounding[GeneralMidi::KEYS];
    /// The last key played, whose note the diagram shows
    int shownKey;
    FmVoiceMonitor monitor;
    double *wave;
    long waveRate;

    FmInstrumentView(const FmInstrumentView &other);
    FmInstrumentView &operator=(const FmInstrumentView &other);

    int getVisibleRows() const;

    static PianoRollBox boxOf(double x, double y, double boxWidth, double boxHeight);

    double getListWidth() const;

    double getArrowWidth() const;

    double getPianoHeight() const;

    FmInstrumentViewPart findElement(double x, double y) const;

    int findField(FmInstrumentSection section, double x, double y) const;

    /**
    The value of a register of an operator of the voice shown
    */
    int registerOf(FmInstrumentSection section, int field) const;

    String describeKey(int key) const;

    String describeElement(const FmInstrumentPart &element) const;

  public:
    FmInstrumentView(const FmInstrumentBank &inBank, const String &inTitle);

    ~FmInstrumentView();

    //= What it shows ==========================================================
    const FmInstrumentBank &getBank() const;

    const String &getTitle() const;

    /**
    The index of the instrument shown, the programs first and then the percussion
    */
    int getInstrumentIndex() const;

    const FmInstrument &getInstrument() const;

    /**
    The voice shown: 0 for the first one and 1 for the second one
    */
    int getVoiceIndex() const;

    const FmVoice &getVoice() const;

    /**
    Whether the voice shown is heard in the notes of the instrument
    */
    BOOLEAN isVoicePlayed() const;

    /**
    Whether the instrument shown is one of the percussion, which has one for each key
    */
    BOOLEAN isPercussion() const;

    /**
    The key that plays an instrument of the percussion
    */
    int getPercussionKey() const;

    /**
    The part of the instrument shown as selected
    */
    const FmInstrumentPart &getSelected() const;

    const FmInstrumentViewPart &getHovered() const;

    void setHovered(const FmInstrumentViewPart &part);

    /**
    Shows an instrument, and the voice of the part selected in it
    */
    void select(int inInstrument, const FmInstrumentPart &part);

    void setVoice(int index);

    //= The list ===============================================================
    /**
    The index in the bank of the first instrument of the list, which has the programs or the percussions
    */
    int getListStart() const;

    int getListSize() const;

    int getFirstRow() const;

    void setFirstRow(int row);

    /**
    The number of an instrument, its program or its key in the percussion, and its name
    */
    String getInstrumentText(int index) const;

    //= The notes ==============================================================
    int getTypingOctave() const;

    void moveTypingOctave(int octaves);

    /**
    Whether a key plays something: all of them with a program, and the ones of the percussion
    */
    BOOLEAN hasSound(int key) const;

    BOOLEAN isSounding(int key) const;

    /**
    A key is pressed: the diagram shows its note, and its instrument when it is one of the percussion
    */
    void pressKey(int key);

    void releaseKey(int key);

    /**
    The key whose note the diagram shows
    */
    int getShownKey() const;

    FmVoiceMonitor &getMonitor();

    const FmVoiceMonitor &getMonitor() const;

    /**
    The pitch of the voice shown in the key shown, in semitones from the key 0
    */
    double getPitch() const;

    /**
    The last samples of what is heard, from the oldest one, for who plays it to write them
    */
    double *getWave();

    const double *getWave() const;

    long getWaveRate() const;

    void setWaveRate(long rate);

    /**
    The first sample of the wave that is drawn: one where it goes up through zero, so that a steady note stays still
    */
    int getFirstShownSample() const;

    //= Where everything is ====================================================
    void reshape(double inWidth, double inHeight);

    double getWidth() const;

    double getHeight() const;

    /**
    The limit of both halves
    */
    double getMiddle() const;

    /**
    The rows of the list
    */
    PianoRollBox getListBox() const;

    PianoRollBox getListScrollBox() const;

    PianoRollBox getListThumbBox() const;

    /**
    Takes the upper side of the thumb to a height
    */
    void moveListThumb(double y);

    /**
    The row of an instrument of the list, which may be out of it
    */
    PianoRollBox getRowBox(int index) const;

    /**
    The place of a button, of the bar of the instrument or of the one of the piano
    */
    PianoRollBox getButtonBox(FmInstrumentViewPartKind kind) const;

    PianoRollBox getVoiceButtonBox(int index) const;

    /**
    The place of the diagram, with its arrows
    */
    PianoRollBox getDiagramBox() const;

    /**
    The box of a column of the diagram: MODULATOR, CARRIER or, for the sound that both make, VOICE
    */
    PianoRollBox getColumnBox(FmInstrumentSection section) const;

    /**
    Where the feedback is written, over the modulator
    */
    PianoRollBox getFeedbackBox() const;

    /**
    The plot of the wave of a column, under its title
    */
    PianoRollBox getWaveBox(FmInstrumentSection section) const;

    /**
    The plot of the envelope of an operator, under its wave
    */
    PianoRollBox getEnvelopeBox(FmInstrumentSection section) const;

    /**
    The line of a register of an operator, or of one of the texts of the sound, under the plots
    */
    PianoRollBox getFieldBox(FmInstrumentSection section, int field) const;

    /**
    The line of the sound that has the offset of the key
    */
    PianoRollBox getKeyOffsetBox() const;

    /**
    The plot of what is heard
    */
    PianoRollBox getSoundBox() const;

    PianoKeyboard getKeyboard() const;

    /**
    The letter of the keyboard of the computer that plays a key, or an empty text
    */
    String getTypingLetter(int key) const;

    //= What is under a point ==================================================
    FmInstrumentViewPart findPart(double x, double y) const;

    //= Texts ==================================================================
    static String getFieldTitle(int field);

    /**
    What a register of an operator of the voice shown says
    */
    String getFieldText(FmInstrumentSection section, int field) const;

    /**
    The lines under the wave of the sound, up to the ones of an operator; the second one is the offset of the key
    */
    String getSoundText(int line) const;

    /**
    What is under the pointer, or how to play when there is nothing to tell
    */
    String describe() const;
};

inline const FmInstrumentBank &FmInstrumentView::getBank() const
{
    return bank;
}

inline const String &FmInstrumentView::getTitle() const
{
    return title;
}

inline int FmInstrumentView::getInstrumentIndex() const
{
    return instrumentIndex;
}

inline int FmInstrumentView::getVoiceIndex() const
{
    return voiceIndex;
}

inline const FmInstrumentPart &FmInstrumentView::getSelected() const
{
    return selected;
}

inline const FmInstrumentViewPart &FmInstrumentView::getHovered() const
{
    return hovered;
}

inline int FmInstrumentView::getFirstRow() const
{
    return firstRow;
}

inline int FmInstrumentView::getTypingOctave() const
{
    return typingOctave;
}

inline int FmInstrumentView::getShownKey() const
{
    return shownKey;
}

inline FmVoiceMonitor &FmInstrumentView::getMonitor()
{
    return monitor;
}

inline const FmVoiceMonitor &FmInstrumentView::getMonitor() const
{
    return monitor;
}

inline double *FmInstrumentView::getWave()
{
    return wave;
}

inline const double *FmInstrumentView::getWave() const
{
    return wave;
}

inline long FmInstrumentView::getWaveRate() const
{
    return waveRate;
}

inline double FmInstrumentView::getWidth() const
{
    return width;
}

inline double FmInstrumentView::getHeight() const
{
    return height;
}

#endif
