#ifndef __SKETCHPAD_OUTPUT_CAPABILITIES__
#define __SKETCHPAD_OUTPUT_CAPABILITIES__

/**
What a display output can do. A missing capability changes the presentation,
never the commands.
*/
class SketchpadOutputCapabilities {
  public:
    enum Retention {
        /** The image is drawn all the time */
        REFRESHED = 0,
        /** The image stays, and parts of it can be drawn again */
        RETAINED,
        /** The image stays until the whole page is erased */
        STORAGE
    };
    enum Pointer {
        NO_POINTER = 0,
        /** Positions on request, each one with a key or a button */
        POINT_AND_CLICK,
        /** All the movement of the pen */
        TRACKING
    };

  private:
    Retention retention;
    Pointer pointer;
    bool showingMovement;
    bool dashingLines;
    int intensityLevels;
    int gridSize;

  public:
    SketchpadOutputCapabilities()
        : retention(REFRESHED), pointer(NO_POINTER), showingMovement(true), dashingLines(false), intensityLevels(256),
          gridSize(1024)
    {
    }

    Retention getRetention() const { return retention; }
    void setRetention(Retention value) { retention = value; }
    Pointer getPointer() const { return pointer; }
    void setPointer(Pointer value) { pointer = value; }
    /** False when the moving parts are shown only at the end of the movement */
    bool isShowingMovement() const { return showingMovement; }
    void setShowingMovement(bool value) { showingMovement = value; }
    /** True when the device makes the dashes of the hidden lines */
    bool isDashingLines() const { return dashingLines; }
    void setDashingLines(bool value) { dashingLines = value; }
    int getIntensityLevels() const { return intensityLevels; }
    void setIntensityLevels(int value) { intensityLevels = value; }
    /** @return the addresses of each side of the square of the scope */
    int getGridSize() const { return gridSize; }
    void setGridSize(int value) { gridSize = value; }
};

#endif
