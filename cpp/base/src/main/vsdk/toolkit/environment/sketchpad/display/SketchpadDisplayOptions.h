#ifndef __SKETCHPAD_DISPLAY_OPTIONS__
#define __SKETCHPAD_DISPLAY_OPTIONS__

/**
What of the drawing is shown.
*/
class SketchpadDisplayOptions {
  private:
    bool showingConstraints;
    bool showingConstruction;
    bool expandingInstances;
    bool showingDecimals;
    // The device draws its own dashed lines
    bool dashedByDevice;
    long maximumStrokes;

  public:
    SketchpadDisplayOptions()
        : showingConstraints(false), showingConstruction(true), expandingInstances(true), showingDecimals(true),
          dashedByDevice(false), maximumStrokes(200000)
    {
    }

    bool isShowingConstraints() const { return showingConstraints; }
    void setShowingConstraints(bool value) { showingConstraints = value; }
    bool isShowingConstruction() const { return showingConstruction; }
    void setShowingConstruction(bool value) { showingConstruction = value; }
    /** False to show each instance as a frame */
    bool isExpandingInstances() const { return expandingInstances; }
    void setExpandingInstances(bool value) { expandingInstances = value; }
    /** True for `1.250`; false for five digits that count thousandths, `+1250` */
    bool isShowingDecimals() const { return showingDecimals; }
    void setShowingDecimals(bool value) { showingDecimals = value; }
    bool isDashedByDevice() const { return dashedByDevice; }
    void setDashedByDevice(bool value) { dashedByDevice = value; }
    long getMaximumStrokes() const { return maximumStrokes; }
    void setMaximumStrokes(long value) { maximumStrokes = value; }
};

#endif
