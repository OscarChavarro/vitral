#ifndef __DOOM_EXAMPLE_DOOM_MAP_VIEWER__
#define __DOOM_EXAMPLE_DOOM_MAP_VIEWER__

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
#include "viewer/PlayerArrow.h"

class DoomMapScene;
class DoomSceneWalker;
class FilePersistenceElement;

/**
Shows the maps of a WAD file with OpenGL 4, one at a time, with their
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
(`PlayerArrow`), which flies with the keys and the mouse of
`CameraControllerAquynza` (Home puts it over the map again), and back to the
player where it was. The function keys change the configuration of the
renderer (`RendererConfigurationController`: F2 wires, F3 surfaces, F7 the
shading, F8 or T the textures, ...). Page Down and Page Up show the next and
the previous map, going round; Shift-2 and Shift-1 show the next and the
previous map, and do nothing at the last and at the first map. The host
calls `tick` with the time while `isAnimated` is true. Escape is left to the
host.
*/class DoomMapViewer {
public:
    /**
    Reads the directory of the WAD and the first map to show.
    @param wadPath the WAD file, kept open while the viewer lives
    @param mapName the first map to show (E1M1, MAP01), or empty for the first
    map of the file
    @param skyFlat the flat of the ceilings of the sky, which are not drawn
    @param skyTexture the sky texture, or empty for the one of the engine for
    the name of each map (`skyTextureOf`)
    @throws java::IOException when the file cannot be read, has no maps, or
    has not the map asked for
    */
    DoomMapViewer(const java::String& wadPath, const java::String& mapName,
                  const java::String& skyFlat, const java::String& skyTexture);
    ~DoomMapViewer();

    /// The modes of the camera
    static const int FREE_MODE = 0;
    static const int GAME_MODE = 1;

    /**
    The name of the WAD, the map, its number and its size, for the title of the window
    */
    java::String getTitle() const;

    /**
    The sky texture of the Doom engine for a map: SKYx for the episode x of
    ExMy, and for MAPxx SKY1 up to MAP11, SKY2 up to MAP20 and SKY3 after it;
    SKY1 for other names
    */
    static java::String skyTextureOf(const java::String& mapName);

    /**
    Goes to a mode of the camera (`GAME_MODE`, `FREE_MODE`), as Tab does: the
    eyes of the player, where it is, or the camera over the whole map
    */
    void setMode(int inMode);
    bool isAnimated() const;
    /**
    Runs the tics of the player that are due at a time, in seconds
    */
    void tick(double currentTime);
    //= Lifecycle, with the OpenGL context of the host current ==============

    void display();
    void reshape(int width, int height);
    void dispose();

    //= Events ==============================================================

    void keyPressed(const KeyEvent& keyEvent);
    void keyReleased(const KeyEvent& keyEvent);
    void mousePressed(const MouseEvent& mouseEvent);
    void mouseReleased(const MouseEvent& mouseEvent);
    void mouseClicked(const MouseEvent& mouseEvent);
    void mouseMoved(const MouseEvent& mouseEvent);
    void mouseDragged(const MouseEvent& mouseEvent);
    void mouseWheelMoved(const MouseEvent& mouseEvent);

private:
    /// The distance a key moves the camera, in map units
    static const double CAMERA_STEP;
    /// The vertical field of view of the engine, in degrees: 2 atan(100 / 160)
    static const double GAME_FIELD_OF_VIEW;

    java::String wadName;
    FilePersistenceElement* wad;
    WadDirectory directory;
    java::ArrayList<int> maps;
    java::String skyFlat;
    java::String skyTexture;
    int current;
    int mode;
    Camera camera;
    CameraControllerAquynza controller;
    /// The player on the map, also in the free mode, where the arrow shows it
    DoomSceneWalker* walker;
    /// The camera at the eyes of the player in `GAME_MODE`, or null in the free mode
    CameraControllerWalker* gameController;
    RendererConfiguration quality;
    RendererConfigurationController qualityController;
    DoomMapScene* scene;
    /// Where the player is, in the free mode
    PlayerArrow arrow;
    /// True once the scene went to the GPU
    bool drawn;

    void show(int index);
    void startThePlayer();
    void lookAtTheWholeMap();
    void lookAsThePlayer();
    /**
    The controller of the events of the mode
    */
    CameraController& activeController();

    DoomMapViewer(const DoomMapViewer& other);
    DoomMapViewer& operator=(const DoomMapViewer& other);
};

/**
True in `GAME_MODE`, where the camera moves with the time
*/
inline bool DoomMapViewer::isAnimated() const
{
    return mode == GAME_MODE;
}

#endif
