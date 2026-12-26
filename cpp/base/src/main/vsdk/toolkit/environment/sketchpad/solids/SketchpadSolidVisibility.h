#ifndef __SKETCHPAD_SOLID_VISIBILITY__
#define __SKETCHPAD_SOLID_VISIBILITY__

#include "java/lang/String.h"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadAppelBackend.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidDrawing.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadView3.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadVisibility3.h"

class SketchpadPicture;
class SketchpadSolidScene;
class SketchpadVisibilityWorker;

/**
The hidden lines of the views of a session, by the solids of its picture. What
is not part of a solid is shown as it is.

In the interactive programs each view has a thread: a view shows its last
finished drawing, or wires before the first, and `update` says when there is a
new one. Without threads `classify` waits for the result.
*/
class SketchpadSolidVisibility : public SketchpadVisibility3 {
  private:
    bool asynchronous;
    SketchpadAppelBackend backend;
    /// OWN: made when they are needed, deleted in the destructor.
    SketchpadVisibilityWorker *workers[SketchpadView3::COUNT];
    SketchpadSolidDrawing drawings[SketchpadView3::COUNT];
    // Of what was asked for the last time, to know if something changed
    long keys[SketchpadView3::COUNT];
    int pictureIds[SketchpadView3::COUNT];

    static long computeKey(const SketchpadSolidScene &scene, const SketchpadView3 &view);
    static java::String toPlace(const java::ArrayList<int> &path, int entityId);
    static void addLoose(const SketchpadModel &model, int pictureId, java::ArrayList<int> &pictures,
        java::ArrayList<int> &path, const java::HashMap<java::String, bool> &known,
        java::ArrayList<SketchpadSegment3> &outSegments);

    SketchpadSolidVisibility(const SketchpadSolidVisibility &);
    SketchpadSolidVisibility &operator=(const SketchpadSolidVisibility &);

  public:
    explicit SketchpadSolidVisibility(bool inAsynchronous);
    ~SketchpadSolidVisibility() override;

    bool classify(const SketchpadModel &model, int pictureId, const SketchpadView3 &view,
        java::ArrayList<SketchpadSegment3> &outSegments) override;
    /** @return true if a drawing was finished: the session has to refresh its display */
    bool update();
    /** @return true while `update` has something to wait for */
    bool isBusy();
    /** @return the time of the last drawing of the view */
    double getMilliseconds(int kind) const { return drawings[kind].getMilliseconds(); }
    /** @return why the view shows wires, or an empty text */
    const java::String &getProblem(int kind) const { return drawings[kind].getProblem(); }
};

#endif
