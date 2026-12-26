#ifndef __SKETCHPAD_DEMO_PLAYER__
#define __SKETCHPAD_DEMO_PLAYER__

#include "jackson/databind/JsonNode.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

#include "vsdk/toolkit/environment/sketchpad/model/SketchpadResult.h"

class SketchpadVisibility3;
class SketchpadSceneLibrary;
class SketchpadSession;

/**
Shows the scenes of a demo, each one for its time, and plays their scripts.
It has its own session, so the drawing of the user is not touched.

The time is given by the caller. The movements of a script are cut into steps
of fixed length, so that the drawings are the same at any speed.
*/
class SketchpadDemoPlayer {
  public:
    enum State { STOPPED = 0, PLAYING, PAUSED };

  private:
    const SketchpadSceneLibrary &library;
    /// OWN: made in `start`, deleted in `stop` and in the destructor; null while stopped.
    SketchpadSession *session;
    /// BORROW: given to each session; of the caller, that keeps it while this object is; may be null.
    SketchpadVisibility3 *visibilityRef;
    State state;
    java::String name;
    java::String title;
    java::String startedBy;
    jackson::databind::JsonNode entries;
    java::ArrayList<jackson::databind::JsonNode> scenes;
    double speed;
    double lastTime;
    bool looping;

    long sceneIndex;
    // In the time of the demo, from the begin of the scene
    double position;
    long stepIndex;
    int nextPiece;
    double stepStart;
    double fromX;
    double fromY;
    double scriptDuration;
    java::String caption;
    java::String problem;

    double getStepDuration(long index) const;
    int countPieces(long index) const;
    double getNextTime() const;
    void runPiece();
    void showScene(long index);
    const jackson::databind::JsonNode &getScript() const;

    SketchpadDemoPlayer(const SketchpadDemoPlayer &);
    SketchpadDemoPlayer &operator=(const SketchpadDemoPlayer &);

  public:
    static constexpr double DEFAULT_SCENE_SECONDS = 5.0;
    static constexpr double DEFAULT_STEP_MILLISECONDS = 500.0;
    static constexpr double MINIMUM_SPEED = 0.05;
    static constexpr double MAXIMUM_SPEED = 50.0;

    /** @param inLibrary must live longer than this object */
    explicit SketchpadDemoPlayer(const SketchpadSceneLibrary &inLibrary);
    ~SketchpadDemoPlayer();

    /** Says what is wrong in a demo, before it is stored or started */
    static SketchpadResult check(const jackson::databind::JsonNode &demo, const SketchpadSceneLibrary &library);

    /**
    @param milliseconds of the clock that is also given to `update`
    @param inStartedBy who asked for it, for the status: "user", "agent"
    */
    SketchpadResult start(const java::String &demoName, double milliseconds, const java::String &inStartedBy);
    void stop();
    SketchpadResult pause();
    SketchpadResult resume(double milliseconds);
    /** Also while paused */
    SketchpadResult goTo(long index);
    SketchpadResult next() { return goTo(sceneIndex + 1); }
    SketchpadResult previous() { return goTo(sceneIndex - 1); }
    SketchpadResult setSpeed(double value);
    /// BORROW: `inVisibilityRef`: see `visibilityRef`.
    void setVisibility(SketchpadVisibility3 *inVisibilityRef) { visibilityRef = inVisibilityRef; }
    void setLooping(bool value) { looping = value; }
    /** Plays what corresponds to the time. After the last scene it stops */
    void update(double milliseconds);

    State getState() const { return state; }
    bool isActive() const { return state != STOPPED; }
    /// BORROW (return): session of this object, null while stopped; valid until `stop`; never deleted by the caller.
    SketchpadSession *getSession() const { return session; }
    const java::String &getName() const { return name; }
    const java::String &getTitle() const { return title; }
    const java::String &getStartedBy() const { return startedBy; }
    double getSpeed() const { return speed; }
    long getSceneIndex() const { return sceneIndex; }
    long getSceneCount() const { return scenes.size(); }
    java::String getSceneName() const;
    /** @return the place of a scene in the demo, or -1 */
    long findScene(const java::String &sceneName) const;
    long getStepIndex() const { return stepIndex; }
    long getStepCount() const { return getScript().size(); }
    double getPosition() const { return position; }
    /** @return milliseconds that the scene lasts at speed 1, with its script */
    double getSceneDuration() const;
    /** What the scene, or the last step with a caption, says */
    const java::String &getCaption() const { return caption; }
    /** @return the first step that failed in this scene, or an empty text */
    const java::String &getProblem() const { return problem; }
};

#endif
