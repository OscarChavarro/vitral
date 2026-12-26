#ifndef __SKETCHPAD_DISPLAY_GENERATOR__
#define __SKETCHPAD_DISPLAY_GENERATOR__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayFile.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayOptions.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadStrokeBuilder.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadWindow.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadTransform2D.h"

class SketchpadEntity;
class SketchpadModel;

/**
Makes the display file of a flat picture, with its instances expanded.
*/
class SketchpadDisplayGenerator {
  private:
    const SketchpadModel &model;
    const SketchpadWindow &window;
    const SketchpadDisplayOptions &options;
    const java::ArrayList<int> &moving;
    SketchpadDisplayFile &file;
    SketchpadStrokeBuilder builder;
    java::ArrayList<int> pictureStack;
    // Of the constraints already drawn, x and y, so that none hides other
    java::ArrayList<double> glyphCenters;

    void drawPicture(int pictureId, const SketchpadTransform2D &toScope, int pathNode, bool pictureMoving,
        double intensity);
    void drawInstance(const SketchpadEntity &instance, const SketchpadTransform2D &toScope, int pathNode,
        bool instanceMoving, double intensity);
    void drawConstraint(const SketchpadEntity &constraint, const SketchpadTransform2D &toScope);
    void drawPoint(const SketchpadEntity &point, const SketchpadTransform2D &toScope, int pathNode,
        bool pointMoving);
    bool isMoving(const SketchpadEntity &entity) const;

  public:
    SketchpadDisplayGenerator(const SketchpadModel &inModel, const SketchpadWindow &inWindow,
        const SketchpadDisplayOptions &inOptions, const java::ArrayList<int> &inMoving,
        SketchpadDisplayFile &outFile);

    void generate(int pictureId);

    /**
    @param movingIds entities that move with the pen; the ones made of them
    move too
    */
    static void generate(const SketchpadModel &model, int pictureId, const SketchpadWindow &window,
        const SketchpadDisplayOptions &options, const java::ArrayList<int> &movingIds,
        SketchpadDisplayFile &outFile);

    /**
    @return where an entity is, for the arms of the constraints: its place,
    or for a number the place of the digits that show it
    @return false if it is nowhere
    */
    static bool findAnchor(const SketchpadModel &model, int id, double &outX, double &outY);
    /** Middle of the variables of a constraint, in the page */
    static bool findGlyphCenter(const SketchpadModel &model, const SketchpadEntity &constraint, double &outX,
        double &outY);
    static java::String formatNumber(double value, bool decimals);

    static constexpr double GLYPH_RADIUS = 0.028;
    static constexpr double POINT_MARK = 0.006;
};

#endif
