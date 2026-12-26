#ifndef __SKETCHPAD_DOCUMENT__
#define __SKETCHPAD_DOCUMENT__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayOptions.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadWindow.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadMode.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadPlace.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadModel.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"
#include "vsdk/toolkit/environment/sketchpad/solver/SketchpadSolver.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadViewSet3.h"

/**
A drawing in use: the model, the current picture with its window, the mode and
the switches; and the commands that change them. The pen, the keys, the panel
and the tools of the agents change the drawing only with these commands.

A command is done completely or, if it fails, the drawing does not change.
When the switch "solve" is on, the constraints are satisfied after each one.
*/
class SketchpadDocument {
  private:
    SketchpadModel model;
    SketchpadMode::Value mode;
    int currentPictureId;
    java::HashMap<int, SketchpadWindow> windows;
    // As the windows, for the pictures in space
    java::HashMap<int, SketchpadViewSet3> viewSets;
    SketchpadDisplayOptions displayOptions;
    bool solving;
    SketchpadSolver solver;
    SketchpadSolveReport report;
    // Grows with every change of what is seen
    long revision;
    // Of the last save or load
    long savedRevision;

    /// OWN: deleted in the destructor and when they are discarded; the last is the newest.
    java::ArrayList<SketchpadModel *> undoModels;
    /// OWN: deleted in the destructor and when they are discarded; the last is the newest.
    java::ArrayList<SketchpadModel *> redoModels;
    /// OWN: state before the command in course, or null; deleted in `endCommand`.
    SketchpadModel *beforeCommand;

    void clearUndo();
    SketchpadResult endCommand(const SketchpadResult &result);
    int resolvePoint(const SketchpadPlace &place, SketchpadResult &outProblem);
    void placeOnCrossed(int pointId, const java::ArrayList<int> &crossed);
    bool hasConstraint(int type, int pointId, int a, int b) const;
    void solveMasters(int pictureId, java::ArrayList<int> &visited);
    SketchpadResult checkEntity(int id) const;
    SketchpadResult checkFlat() const;

    SketchpadDocument(const SketchpadDocument &);
    SketchpadDocument &operator=(const SketchpadDocument &);

  public:
    SketchpadDocument();
    ~SketchpadDocument();

    // State
    const SketchpadModel &getModel() const { return model; }
    /** For loading and for the pen; call `touch` after a change */
    SketchpadModel &getModel() { return model; }
    int getCurrentPictureId() const { return currentPictureId; }
    SketchpadMode::Value getMode() const { return mode; }
    void setMode(SketchpadMode::Value value);
    const SketchpadWindow &getWindow() const;
    const SketchpadWindow &getWindow(int pictureId) const;
    void setWindow(const SketchpadWindow &value);
    void setWindow(int pictureId, const SketchpadWindow &value);
    /** @return true if the current picture is in space: see `SketchpadCommands3` */
    bool isThreeDimensional() const { return model.getPicture(currentPictureId)->isThreeDimensional(); }
    const SketchpadViewSet3 &getViewSet() const { return getViewSet(currentPictureId); }
    const SketchpadViewSet3 &getViewSet(int pictureId) const;
    void setViewSet(const SketchpadViewSet3 &value) { setViewSet(currentPictureId, value); }
    void setViewSet(int pictureId, const SketchpadViewSet3 &value);
    const SketchpadDisplayOptions &getDisplayOptions() const { return displayOptions; }
    void setDisplayOptions(const SketchpadDisplayOptions &value);
    bool isSolving() const { return solving; }
    void setSolving(bool value);
    /** Only the switch: the drawing stays as it is */
    void restoreSolving(bool value) { solving = value; }
    SketchpadSolver &getSolver() { return solver; }
    const SketchpadSolveReport &getReport() const { return report; }
    long getRevision() const { return revision; }
    void touch() { revision++; }
    bool isModified() const { return revision != savedRevision; }
    void setSaved() { savedRevision = revision; }
    /** Takes other drawing, with an empty history */
    void replaceModel(const SketchpadModel &other, int pictureId);

    // Commands with more than a step, as a movement: all between these two
    // calls is one command for `undo`
    void beginCommand();
    /** @param keep false to leave the drawing as it was in `beginCommand` */
    void endCommand(bool keep);
    bool canUndo() const { return !undoModels.isEmpty(); }
    SketchpadResult undo();
    SketchpadResult redo();

    // Pictures
    SketchpadResult createPicture(const java::String &name, bool threeDimensional);
    SketchpadResult selectPicture(int pictureId);
    SketchpadResult renamePicture(int pictureId, const java::String &name);
    SketchpadResult deletePicture(int pictureId);

    // Drawing. They return the main new entity
    SketchpadResult createPoint(const SketchpadPlace &place);
    SketchpadResult createLine(const SketchpadPlace &start, const SketchpadPlace &end);
    /** @param sweep its sign and turns are used, the angle is that of the places */
    SketchpadResult createArc(const SketchpadPlace &center, const SketchpadPlace &start, const SketchpadPlace &end,
        double sweep);
    SketchpadResult createText(const java::String &text, double size, double angle, double x, double y);
    /** A number and the digits that show it */
    SketchpadResult createNumber(double value, double size, double angle, double x, double y);
    /** Other digits for a number that exists */
    SketchpadResult createDigits(int scalarId, double size, double angle, double x, double y);
    /** @param size 0 for the natural size of the master */
    SketchpadResult createInstance(int masterPictureId, double size, double angle, double x, double y);
    /** @param variation `SketchpadTopologyEditor::NEAREST_VARIATION` to choose the nearest */
    SketchpadResult createConstraint(int type, const java::ArrayList<int> &references, int variation);
    /**
    Moves an entity to a place, with what it is made of: a line keeps its
    direction and length, and `x`, `y` is for its first point
    */
    SketchpadResult moveEntity(int id, double x, double y);
    SketchpadResult setSizeAndAngle(int id, double size, double angle);
    SketchpadResult setScalar(int id, double value);
    SketchpadResult setText(int id, const java::String &text);
    SketchpadResult setConstraintVariation(int id, int variation);
    SketchpadResult mergeEntities(int a, int b);
    SketchpadResult deleteEntity(int id);
    SketchpadResult setFixed(int id, bool fixed);
    SketchpadResult setVisibility(int id, SketchpadVisibility::Value visibility);
    SketchpadResult setAttacher(int id, bool attacher);
    SketchpadResult setDesignated(int id, bool designated);
    void clearDesignations();
    SketchpadResult changeInstance(int instanceId, int masterPictureId);
    SketchpadResult dismember(int instanceId);
    /** See `SketchpadTopologyEditor::copyDefinition` */
    SketchpadResult copyDefinition(int definitionId, const java::ArrayList<int> &targets, double x, double y,
        double scale, java::ArrayList<int> &outCopies);
    SketchpadResult takeSnapshot();
    /** Line: H for its ends. 4-thing: E */
    SketchpadResult makeHorizontalOrVertical(int id);
    SketchpadResult deleteAllConstraints();
    /** Points that are part of nothing */
    SketchpadResult deleteLoosePoints();

    // For the pen
    /** Merges or constrains a point with what is at the place where it was left */
    SketchpadResult dropPoint(int pointId, const SketchpadPlace &place);
    /** Points of the page that move with an entity: itself, or its ends */
    java::ArrayList<int> getMovedVariables(int id) const;
    /** Puts the points of the instances of the picture in their places */
    void carryAttachers(int pictureId);

    /** Satisfies the constraints of the current picture */
    const SketchpadSolveReport &solve(const java::ArrayList<int> &held);
    const SketchpadSolveReport &solve();
};

#endif
