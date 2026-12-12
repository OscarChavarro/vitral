#ifndef __DOOM_EXAMPLE_MAP_VIEWER__
#define __DOOM_EXAMPLE_MAP_VIEWER__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/gui/CameraControllerAquynza.h"
#include "vsdk/toolkit/gui/CameraControllerWalker.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/RendererConfigurationController.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/physics/doom/DoomDemoPlayback.h"
#include "viewer/DoomMapThingViewer.h"

class DoomDemo;
class DoomMapScene;
class DoomSceneWalker;
class FilePersistenceElement;

/**
Shows the maps of a WAD file with OpenGL 1, one at a time, with their
textures, their flats and their sky (`DoomMapScene`). It is a component
without a window: its host makes an OpenGL context current and calls its
lifecycle (`display`, `reshape`, `dispose`) and its key and mouse methods.

The camera starts in `GAME_MODE`: it is the eyes of the first player, which
starts where its thing is and walks on the map as in the game
(`CameraControllerWalker` with a `DoomSceneWalker`: the arrows, W A S D,
Shift, Alt, Caps Lock and dragging the mouse), climbing the steps, falling
and with the bob of the walk. There is no game: no weapon, no doors that
open, no exits. The map does not change, so the player goes through the
lines with a sector behind them (the doors, the secret doors, the windows)
and only the one sided walls stop it. Home puts the player at its start
again. Tab goes to the free camera, over the whole map and looking at its
center, with a yellow arrow where the player is and facing where it looks
(`DoomMapThingViewer`), which flies with the keys and the mouse of
`CameraControllerAquynza` (Home puts it over the map again), and back to the
player where it was. The function keys change the configuration of the
renderer (`RendererConfigurationController`: F2 wires, F3 surfaces, F7 the
shading, F8 or T the textures, ...). Page Down and Page Up show the next and
the previous map, going round; Shift-2 and Shift-1 show the next and the
previous map, and do nothing at the last and at the first map. The host
calls `tick` with the time while `isAnimated` is true. Escape is left to the
host.

`playDemo` plays a demo (`DoomDemoPlayback`): it shows the map of the demo
and the camera is the eyes of the player, which walks with the commands of
the demo from the start of the first player instead of the keys and the
mouse. Only the walk: there are no monsters, no weapons and no doors that
open, so the walk drifts from the one of the game as soon as the game would
have gone another way. `pauseDemoAt` stops it after a given tic, going
forward from the tic where it is or playing it again from its start to go
back, and `resumeDemo` goes on from there. The demo goes on in both modes: Tab
goes to the free camera, where the yellow arrow walks with the player while the camera flies
with the keys and the mouse, and back to the eyes of the player. At the eyes
of the player only Tab and the keys of the renderer act, and the maps do not
change while it plays; `stopDemo` goes back to the mode before it.

`selectThings` shows things of the map in its scene (`DoomMapThingViewer`):
all of them or one, as blocks of the shape and the color of their category
(yellow arrows for the starts of the players, red arrows for the monsters,
cyan stars for the destinations of the teleports...), in both modes: over
the scene in the free mode, and in it at the eyes of the player.
`unselectAllThings` removes them, and showing another map too.

C++ port note: without exceptions (Turbo C++ 3.0), a WAD file or a map that
can not be read leaves its message (the one of the IOException of the cpp
port) in `getProblem`: the constructor reads nothing more, and `keyPressed`
keeps the map that was shown.
*/
class DoomMapViewer {
public:
    /**
    Reads the directory of the WAD and the first map to show.
    @param wadPath the WAD file, kept open while the viewer lives
    @param mapName the first map to show (E1M1, MAP01), or empty for the first
    map of the file
    @param skyFlat the flat of the ceilings of the sky, which are not drawn
    @param skyTexture the sky texture, or empty for the one of the engine for
    the name of each map (`skyTextureOf`)
    C++ port note: when the file cannot be read, has no maps, or has not the
    map asked for, `getProblem` says it (the IOException of the cpp port),
    and the viewer must not be used
    */
    DoomMapViewer(const String& wadPath, const String& mapName,
                  const String& skyFlat, const String& skyTexture);
    ~DoomMapViewer();

    /// The modes of the camera
    enum { FREE_MODE = 0, GAME_MODE = 1 };

    /**
    The message of the last failure to read the WAD file or a map, empty when
    there was none (C++ port note: the IOException of the cpp port)
    */
    const String& getProblem() const;

    /**
    The name of the WAD, the map, its number and its size, for the title of
    the window, and the demo that plays
    */
    String getTitle() const;

    /**
    Plays a demo: shows its map and makes the player walk from its start with
    the commands of the demo, at the eyes of the player, from the tic
    `firstTic` (the tics before it are played at once). A demo that plays is
    replaced, in the mode it was watched.
    @param name the name of the demo, its lump
    @param inDemo the demo, not owned: it must outlive its play (until
    `stopDemo`, another `playDemo` or the end of the viewer)
    @param firstTic the first tic to watch
    C++ port note: FALSE, with the message in `getProblem` (the IOException
    of the cpp port), when the WAD has not the map of the demo or it can not
    be read
    */
    BOOLEAN playDemo(const String& name, const DoomDemo* inDemo, long firstTic);

    /**
    Pauses a demo after its first `tics` tics, playing it when it is not the
    demo that plays: the tics after the current one are played at once, and
    an earlier tic plays the demo again from its start
    @param name the name of the demo, its lump
    @param inDemo the demo, not owned, as in `playDemo`
    @param tics the tics played before the pause
    C++ port note: FALSE, with the message in `getProblem` (the IOException
    of the cpp port), when the WAD has not the map of the demo or it can not
    be read
    */
    BOOLEAN pauseDemoAt(const String& name, const DoomDemo* inDemo, long tics);

    /**
    Shows the map with a name (E1M1, MAP01), unless it is the map shown or a
    demo plays, which keeps its map
    @return whether the WAD has a map with that name
    C++ port note: when the map can not be read, its message is in
    `getProblem` (the IOException of the cpp port), empty otherwise
    */
    BOOLEAN showMapNamed(const String& mapName);

    /**
    Shows things of the map with a name in its scene: all of them, or the
    one with an index among the things of the map; nothing when it is not
    the map shown
    @param thing the index of the thing, or -1 for all of them
    @return whether the map is the map shown
    */
    BOOLEAN selectThings(const String& mapName, long thing);

    /**
    Removes the things shown in the scene
    */
    void unselectAllThings();

    /**
    Goes on with a paused demo, from its tic
    */
    void resumeDemo();

    /**
    Whether a demo is paused
    */
    BOOLEAN isDemoPaused() const;

    /**
    Stops the demo that plays, if any, and goes back to the mode of the
    camera before it
    */
    void stopDemo();

    /**
    The name of the demo that plays, or empty for none (C++ port note: null
    in the TypeScript port)
    */
    String getDemoName() const;

    /**
    The sky texture of the Doom engine for a map: SKYx for the episode x of
    ExMy, and for MAPxx SKY1 up to MAP11, SKY2 up to MAP20 and SKY3 after it;
    SKY1 for other names
    */
    static String skyTextureOf(const String& mapName);

    /**
    Goes to a mode of the camera (`GAME_MODE`, `FREE_MODE`), as Tab does: the
    eyes of the player, where it is, or the camera over the whole map
    */
    void setMode(long inMode);
    BOOLEAN isAnimated() const;
    /**
    Runs the tics of the player that are due at a time, in seconds
    */
    void tick(double currentTime);
    //= Lifecycle, with the OpenGL context of the host current ==============

    void display();
    void reshape(long width, long height);
    void dispose();

    //= Events ==============================================================

    /**
    C++ port note: FALSE when a map could not be read, with its message in
    `getProblem` (the IOException of the cpp port)
    */
    BOOLEAN keyPressed(const KeyEvent& keyEvent);
    void keyReleased(const KeyEvent& keyEvent);
    void mousePressed(const MouseEvent& mouseEvent);
    void mouseReleased(const MouseEvent& mouseEvent);
    void mouseClicked(const MouseEvent& mouseEvent);
    void mouseMoved(const MouseEvent& mouseEvent);
    void mouseDragged(const MouseEvent& mouseEvent);
    void mouseWheelMoved(const MouseEvent& mouseEvent);

private:
    /**
    The demo that plays: its commands, the player that walks with them, with
    its own eyes for the free mode, the mode of the camera before it, and
    whether it is paused
    */
    class PlayingDemo {
      public:
        String name;
        DoomDemoPlayback playback;
        Camera eyes;
        /// Created once the tics before the first one to watch are played
        CameraControllerWalker* player;
        long previousMode;
        BOOLEAN paused;

        PlayingDemo(const String& inName, const DoomDemo* inDemo, long inPreviousMode);
        ~PlayingDemo();

      private:
        PlayingDemo(const PlayingDemo& other);
        PlayingDemo& operator=(const PlayingDemo& other);
    };

    /// The distance a key moves the camera, in map units
    static const double CAMERA_STEP;
    /// The vertical field of view of the engine, in degrees: 2 atan(100 / 160)
    static const double GAME_FIELD_OF_VIEW;

    String wadName;
    FilePersistenceElement* wad;
    WadDirectory directory;
    ArrayList<long> maps;
    String skyFlat;
    String skyTexture;
    long current;
    long mode;
    Camera camera;
    CameraControllerAquynza controller;
    /// The player on the map, also in the free mode, where the arrow shows it
    DoomSceneWalker* walker;
    /// The camera at the eyes of the player in `GAME_MODE`, or null in the free mode
    CameraControllerWalker* gameController;
    RendererConfiguration quality;
    RendererConfigurationController qualityController;
    DoomMapScene* scene;
    /// The selected things of the map, and where the player is in the free mode
    DoomMapThingViewer things;
    /// True once the scene went to the GPU
    BOOLEAN drawn;
    String problem;
    /// The demo that plays, with the mode of the camera before it, or NULL
    PlayingDemo* demo;

    /**
    C++ port note: FALSE, with the message in `problem`, when the map can not
    be read
    */
    BOOLEAN show(long index);
    void startThePlayer();
    void lookAtTheWholeMap();
    void lookAsThePlayer();
    /**
    C++ port note: deletes the controller of `GAME_MODE`, unless it is the
    player of the demo, which the demo owns
    */
    void releaseGameController();
    BOOLEAN hasEpisodes() const;
    long indexOfMap(const String& mapName) const;
    BOOLEAN isWatchingTheDemo() const;
    void keyPressedInTheDemo(const KeyEvent& keyEvent);
    /**
    The controller of the events of the mode
    */
    CameraController& activeController();

    DoomMapViewer(const DoomMapViewer& other);
    DoomMapViewer& operator=(const DoomMapViewer& other);
};

/**
True in `GAME_MODE`, where the camera moves with the time, and while a demo
plays
*/
inline BOOLEAN DoomMapViewer::isAnimated() const
{
    return mode == GAME_MODE || demo != NULL;
}

inline const String& DoomMapViewer::getProblem() const
{
    return problem;
}

#endif
