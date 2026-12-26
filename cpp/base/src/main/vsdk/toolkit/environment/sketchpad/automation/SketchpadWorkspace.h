#ifndef __SKETCHPAD_WORKSPACE__
#define __SKETCHPAD_WORKSPACE__

#include "vsdk/toolkit/environment/sketchpad/demo/SketchpadDemoPlayer.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadSession.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadSceneLibrary.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidVisibility.h"

/**
Everything of a running program that does not depend on its shell: the session
of the user, the library of scenes and the demo that may be playing over them.
*/
class SketchpadWorkspace {
  private:
    SketchpadSceneLibrary library;
    SketchpadSolidVisibility visibility;
    SketchpadSolidVisibility demoVisibility;
    SketchpadSession session;
    SketchpadDemoPlayer player;
    double time;

    SketchpadWorkspace(const SketchpadWorkspace &);
    SketchpadWorkspace &operator=(const SketchpadWorkspace &);

  public:
    /** @param asynchronous true to make the hidden lines in other threads: see `SketchpadSolidVisibility` */
    explicit SketchpadWorkspace(const SketchpadSceneLibrary &inLibrary, bool asynchronous = false)
        : library(inLibrary), visibility(asynchronous), demoVisibility(asynchronous), player(library), time(0.0)
    {
        session.setVisibility(&visibility);
        player.setVisibility(&demoVisibility);
    }

    const SketchpadSceneLibrary &getLibrary() const { return library; }
    /** @return that of the user, also while a demo plays */
    SketchpadSession &getUserSession() { return session; }
    SketchpadDemoPlayer &getPlayer() { return player; }
    /** @return what is seen: the session of the demo, or that of the user */
    SketchpadSession &getVisibleSession()
    {
        return player.getSession() == nullptr ? session : *player.getSession();
    }

    /** @param milliseconds of any clock that does not go back */
    void setTime(double milliseconds)
    {
        time = milliseconds;
        player.update(time);
    }
    double getTime() const { return time; }
    /** Of the session that is seen */
    SketchpadSolidVisibility &getVisibility() { return player.getSession() == nullptr ? visibility : demoVisibility; }
    /** Shows the hidden lines that were finished in other thread */
    void updateVisibility()
    {
        if ( getVisibility().update() ) {
            getVisibleSession().refreshDisplay();
        }
    }
};

#endif
