#ifndef __VSDK_SAMPLED_INSTR_VIEW__
#define __VSDK_SAMPLED_INSTR_VIEW__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/music/InstrumentView.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentSection.h"
#include "vsdk/toolkit/media/music/synthesis/SampledVoiceMonitor.h"

class SampledEnvelope;
class SampledInstrument;
class SampledInstrumentMap;
class SampledRegion;

/**
The `InstrumentView` of a `SampledInstrumentMap`, such as the one of the patches of the Gravis UltraSound, which shows
how an instrument of recorded sounds works. Over the diagram are its regions, each one in the keys that play it, and the
diagram has three columns of the region chosen:
- what was recorded: all of its samples, with the loop marked, and the loop on its own.
- how it changes along a note: its envelope, with the key pressed and after it is released, its tremolo and its vibrato.
- what is heard with the key shown: some milliseconds of it, at their pitch and their loudness.

While a note plays, marks go over the samples and the envelope. The elements are the numbers of `SampledInstrumentPart`.
`SampledInstrumentViewPainter` gives what to draw.

The instruments come one by one (`addInstrument`), since each one is a file: who has the files asks for the ones of
`getMissingFiles` each time that the instrument shown changes, and tells the ones that can not be read (`refuseFile`).

C++ port of Java's `vsdk.toolkit.gui.music.sampledsynthesis.SampledInstrumentView`.
C++ port note: it owns the instruments.
*/
class SampledInstrumentView : public InstrumentView
{
  public:
    /// The columns of the diagram
    enum { RECORDING = 0 };
    enum { ENVELOPE = 1 };
    enum { SOUND = 2 };
    enum { COLUMNS = 3 };
    /// The lines of text of a column
    enum { LINES = 5 };

    /// The seconds that the envelope is drawn with the key pressed, and after it is released
    static const double PRESSED_SECONDS;
    static const double RELEASED_SECONDS;
    /// The seconds of the plots of the tremolo and the vibrato, of the start of a region without a loop, and of what is
    /// heard
    static const double OSCILLATION_SECONDS;
    static const double START_SECONDS;
    static const double HEARD_SECONDS;

  private:
    SampledInstrumentBank bank;
    ArrayList<String> refusedFiles;
    String extension;
    int firstPercussionKey;
    int percussionCount;
    int regionIndex;
    SampledInstrumentPart selected;
    SampledVoiceMonitor monitor;

    static BOOLEAN hasFile(const ArrayList<String> &files, const String &file);

    void addMissing(ArrayList<String> &files, const String &file) const;

    /**
    The plots of a column, under its title: all of them in one box
    */
    PianoRollBox getPlotsBox(int column) const;

    PianoRollBox getPlotBox(int column, int row) const;

    PianoRollBox getHalfBox(int half) const;

    SampledInstrumentSection findSection(int column, double x, double y) const;

    static String getRecordingText(const SampledRegion &region, int line);

    String getEnvelopeText(const SampledRegion &region, int line) const;

    /**
    The seconds of the way through some levels, until one that is silence
    @param loss the one where it starts
    */
    static double timeTo(const SampledEnvelope &envelope, double loss, int firstLevel, int lastLevel);

    String getSoundText(const SampledRegion &region, int line) const;

  protected:
    virtual void showInstrument();

    virtual void showElement(int element);

    virtual int findElement(double x, double y) const;

    virtual String describeElement(int number) const;

    virtual void startMonitor(int key);

    virtual void releaseMonitor();

  public:
    /**
    @param map the instruments, without any of them yet
    @param inExtension the one of the files of the map, with its dot
    */
    SampledInstrumentView(const SampledInstrumentMap &map, const String &inExtension,
                          const String &inTitle);

    //= The files ==============================================================
    const SampledInstrumentBank &getBank() const;

    /**
    The file of an instrument, without its extension, or an empty text
    */
    const String &getFile(int index) const;

    /**
    The index of the first instrument that a file plays, or -1
    */
    int findInstrument(const String &file) const;

    /**
    The files that are needed and are not there: the one of the program shown, or the ones of the whole percussion,
    whose keys play all of them, with the one of the instrument shown first
    */
    ArrayList<String> getMissingFiles() const;

    /**
    The instrument of a file that was missing, which is owned by the view
    */
    /// OWN: `instrument`: ownership passes to `bank`; deleted here when the bank already has the
    /// file, or with the bank.
    void addInstrument(const String &file, SampledInstrument *instrument);

    /**
    A file that can not be read: its instruments do not sound
    */
    void refuseFile(const String &file);

    //= The instruments ========================================================
    virtual int getProgramCount() const;

    virtual int getPercussionCount() const;

    virtual int getFirstPercussionKey() const;

    virtual BOOLEAN hasPercussion(int key) const;

    /**
    The name that General MIDI gives to it, or the one of its file
    */
    virtual String getInstrumentName(int index) const;

    virtual String getInstrumentTitle() const;

    /**
    The instrument shown, or null when its file is not there
    */
    /// BORROW (return): result of `SampledInstrumentBank::getProgram`, result of
    /// `SampledInstrumentBank::getPercussion`; never deleted by the caller.
    const SampledInstrument *getInstrument() const;

    /**
    Why there is no instrument to show
    */
    String getMissingText() const;

    virtual BOOLEAN hasSound(int key) const;

    /**
    Shows an instrument, and the region of the part selected in it
    */
    void select(int instrument, const SampledInstrumentPart &part);

    /**
    The part of the instrument shown as selected
    */
    const SampledInstrumentPart &getSelected() const;

    int getRegionIndex() const;

    /**
    The region shown, or null when its file is not there
    */
    /// BORROW (return): address of `getRegion`; never deleted by the caller.
    const SampledRegion *getRegion() const;

    virtual int getTabCount() const;

    virtual String getTabText(int tab) const;

    virtual int getTab() const;

    virtual void setTab(int tab);

    virtual BOOLEAN isTabPlayed(int tab) const;

    //= The notes ==============================================================
    virtual void advanceMonitor(double seconds);

    virtual BOOLEAN isMonitorActive() const;

    const SampledVoiceMonitor &getMonitor() const;

    //= Where the diagram is ===================================================
    /**
    The place of the regions, with some keys at their sides
    */
    PianoRollBox getRegionsBox() const;

    /**
    Where a pitch is over the place of the regions
    */
    double getPitchX(double pitch) const;

    /**
    The place of a region of the instrument shown: from its lowest key to its highest one
    */
    PianoRollBox getRegionBox(int index) const;

    /**
    @param column RECORDING, ENVELOPE or SOUND
    */
    PianoRollBox getColumnBox(int column) const;

    PianoRollBox getSamplesBox() const;

    PianoRollBox getLoopBox() const;

    PianoRollBox getEnvelopeBox() const;

    PianoRollBox getTremoloBox() const;

    PianoRollBox getVibratoBox() const;

    /**
    The plot of what is heard of the region with the key shown
    */
    PianoRollBox getHeardBox() const;

    PianoRollBox getLineBox(int column, int line) const;

    //= Texts ==================================================================
    static String getColumnTitle(int column);

    static String getLineTitle(int column, int line);

    static SampledInstrumentSection getLineSection(int column, int line);

    /**
    A line of a column, for a region that is there
    */
    String getLineText(int column, int line) const;
};

inline const SampledInstrumentBank &SampledInstrumentView::getBank() const
{
    return bank;
}

inline const SampledInstrumentPart &SampledInstrumentView::getSelected() const
{
    return selected;
}

inline int SampledInstrumentView::getRegionIndex() const
{
    return regionIndex;
}

inline const SampledVoiceMonitor &SampledInstrumentView::getMonitor() const
{
    return monitor;
}

#endif
