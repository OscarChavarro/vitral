#ifndef __VSDK_INSTRUMENT_VIEW__
#define __VSDK_INSTRUMENT_VIEW__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPart.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPartKind.h"
#include "vsdk/toolkit/gui/music/PianoKeyboard.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"

/**
The state of a view that shows how the instruments of a synthesizer work and plays them. It has two halves:
- the upper one has a list of the instruments, the programs or the percussion, and the diagram of the one chosen, which
  each kind of synthesis has its own (the classes that extend this one).
- the lower one has the wave of what is heard, and under it the piano that plays it.

It decides where everything is, in pixels from the upper left corner of the surface, and what is under a point, and
knows nothing about how the sound is made or how it is drawn: `InstrumentViewController` takes the events of the user to
it. The diagram has elements, which are numbers of the kind of the synthesis, with WHOLE_INSTRUMENT for none of them.

C++ port of Java's `vsdk.toolkit.gui.music.InstrumentView`.
C++ port note: the wave is out of the object, since both do not fit in a segment of the memory of DOS, and the view can
not be copied.
*/
class InstrumentView
{
  public:
    /// The element that is the instrument and none of its parts
    enum { WHOLE_INSTRUMENT = 0 };

    static const double BAR_HEIGHT;
    static const double ROW_HEIGHT;
    static const double SCROLL_SIZE;
    static const double GAP;
    static const double TITLE_HEIGHT;
    /// The height of a line of text of the diagram
    static const double FIELD_HEIGHT;
    /// The samples of the wave of what is heard that are taken, and the ones that are drawn
    enum { WAVE_SAMPLES = 4096 };
    enum { SHOWN_SAMPLES = 2048 };
    /// The key whose note is seen before any other one is played
    enum { FIRST_KEY = 60 };

  private:
    String title;
    double width;
    double height;
    int instrumentIndex;
    InstrumentViewPart hovered;
    /// The first instrument seen in the list, among the programs or the percussions
    int firstRow;
    BOOLEAN revealing;
    /// The C that the first key of the keyboard of the computer plays
    int typingOctave;
    BOOLEAN sounding[GeneralMidi::KEYS];
    /// The last key played, whose note the diagram shows
    int shownKey;
    /// OWN: deleted in `InstrumentView::~InstrumentView`.
    double *wave;
    long waveRate;

    InstrumentView(const InstrumentView &other);
    InstrumentView &operator=(const InstrumentView &other);

    int getVisibleRows() const;

    double getListWidth() const;

    double getPianoHeight() const;

    String describeKey(int key) const;

  protected:
    explicit InstrumentView(const String &inTitle);

    //= What each kind of synthesis has ========================================
    /**
    Another instrument is shown: what was of the last one is left
    */
    virtual void showInstrument() = 0;

    /**
    An element of the instrument shown is selected
    */
    virtual void showElement(int element) = 0;

    /**
    The element of the diagram under a point of it, or WHOLE_INSTRUMENT
    */
    virtual int findElement(double x, double y) const = 0;

    virtual String describeElement(int element) const = 0;

    /**
    The note of a key of the instrument shown starts
    */
    virtual void startMonitor(int key) = 0;

    virtual void releaseMonitor() = 0;

    //= For the diagrams =======================================================
    void setShownKey(int key);

    static PianoRollBox boxOf(double x, double y, double boxWidth, double boxHeight);

    BOOLEAN isNarrow() const;

  public:
    virtual ~InstrumentView();

    //= What each kind of synthesis has ========================================
    virtual int getProgramCount() const = 0;

    virtual int getPercussionCount() const = 0;

    /**
    The key of the first instrument of the percussion; the next ones are the next keys
    */
    virtual int getFirstPercussionKey() const = 0;

    virtual BOOLEAN hasPercussion(int key) const = 0;

    virtual String getInstrumentName(int index) const = 0;

    /**
    The buttons that choose what the diagram shows of the instrument, or 0
    */
    virtual int getTabCount() const = 0;

    virtual String getTabText(int tab) const = 0;

    virtual int getTab() const = 0;

    virtual void setTab(int tab) = 0;

    /**
    Whether what a tab shows is heard in the notes of the instrument
    */
    virtual BOOLEAN isTabPlayed(int tab) const = 0;

    /**
    The note shown goes on
    */
    virtual void advanceMonitor(double seconds) = 0;

    /**
    Whether the note shown is heard still
    */
    virtual BOOLEAN isMonitorActive() const = 0;

    //= What it shows ==========================================================
    const String &getTitle() const;

    /**
    The index of the instrument shown, the programs first and then the percussion
    */
    int getInstrumentIndex() const;

    int getInstrumentCount() const;

    /**
    Whether the instrument shown is one of the percussion, which has one for each key
    */
    BOOLEAN isPercussion() const;

    /**
    The key that plays an instrument of the percussion
    */
    int getPercussionKey() const;

    const InstrumentViewPart &getHovered() const;

    void setHovered(const InstrumentViewPart &part);

    /**
    Shows an instrument, with one of its elements selected
    */
    void selectElement(int inInstrument, int element);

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

    /**
    What the bar says of the instrument shown
    */
    virtual String getInstrumentTitle() const;

    //= The notes ==============================================================
    int getTypingOctave() const;

    void moveTypingOctave(int octaves);

    /**
    Whether a key plays something: all of them with a program, and the ones of the percussion
    */
    virtual BOOLEAN hasSound(int key) const;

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

    /**
    The last samples of what is heard, from the oldest one, for who plays it to write them
    */
    /// BORROW (return): attribute `wave`; never deleted by the caller.
    double *getWave();

    /// BORROW (return): attribute `wave`; never deleted by the caller.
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
    PianoRollBox getButtonBox(InstrumentViewPartKind kind) const;

    PianoRollBox getTabBox(int index) const;

    /**
    The place of the diagram, with its arrows
    */
    PianoRollBox getDiagramBox() const;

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
    InstrumentViewPart findPart(double x, double y) const;

    //= Texts ==================================================================
    /**
    What is under the pointer, or how to play when there is nothing to tell
    */
    String describe() const;
};

inline const String &InstrumentView::getTitle() const
{
    return title;
}

inline int InstrumentView::getInstrumentIndex() const
{
    return instrumentIndex;
}

inline const InstrumentViewPart &InstrumentView::getHovered() const
{
    return hovered;
}

inline int InstrumentView::getFirstRow() const
{
    return firstRow;
}

inline int InstrumentView::getTypingOctave() const
{
    return typingOctave;
}

inline int InstrumentView::getShownKey() const
{
    return shownKey;
}

inline double *InstrumentView::getWave()
{
    return wave;
}

inline const double *InstrumentView::getWave() const
{
    return wave;
}

inline long InstrumentView::getWaveRate() const
{
    return waveRate;
}

inline double InstrumentView::getWidth() const
{
    return width;
}

inline double InstrumentView::getHeight() const
{
    return height;
}

#endif
