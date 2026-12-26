#ifndef __SKETCHPAD_STROKE_BUILDER__
#define __SKETCHPAD_STROKE_BUILDER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayFile.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayOptions.h"

/**
Adds strokes to a display file, with the tags that are set at that moment:
cuts them by the sides of the scope, or of a view inside it, and makes dashes, arcs and letters. All in
scope coordinates.
*/
class SketchpadStrokeBuilder {
  private:
    /// BORROW: display file of the caller, valid while this object is; never deleted here.
    SketchpadDisplayFile *fileRef;
    const SketchpadDisplayOptions &options;
    // Those of the moving parts, that go at the end
    java::ArrayList<SketchpadStroke> tail;
    int entityId;
    int pathNode;
    SketchpadStrokeClass::Value strokeClass;
    double intensity;
    bool moving;
    int view;
    double minX;
    double minY;
    double maxX;
    double maxY;
    double depth;
    bool pickOnly;

    void emit(double x0, double y0, double x1, double y1, double depth0, double depth1);

  public:
    /// BORROW: `inFileRef`: see `fileRef`.
    SketchpadStrokeBuilder(SketchpadDisplayFile *inFileRef, const SketchpadDisplayOptions &inOptions);

    void setTags(int inEntityId, int inPathNode, SketchpadStrokeClass::Value inClass, double inIntensity,
        bool inMoving);
    /** What comes next is of a view (`SketchpadView3::Kind`), that is this part of the scope */
    void setView(int inView, double inMinX, double inMinY, double inMaxX, double inMaxY);
    /** For what is added without depth */
    void setDepth(double value) { depth = value; }
    /** What comes next is found by the pen and not shown */
    void setPickOnly(bool value) { pickOnly = value; }
    bool isFull() const;

    void addLine(double x0, double y0, double x1, double y1) { addLine(x0, y0, x1, y1, depth, depth); }
    void addLine(double x0, double y0, double x1, double y1, double depth0, double depth1);
    void addArc(double centerX, double centerY, double radius, double startAngle, double sweep);
    /**
    @param cosine and `sine` direction of the text, clockwise as in the thesis
    @param x and `y` middle of the text
    @param height of the characters
    */
    void addText(const java::String &text, double cosine, double sine, double x, double y, double height);
    void addMark(double x, double y, double halfSize, bool diagonal);

    /** Puts the moving parts after the others */
    void finish();
};

#endif
