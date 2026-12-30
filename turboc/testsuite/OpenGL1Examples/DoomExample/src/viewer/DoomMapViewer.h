#ifndef __DOOM_EXAMPLE_MAP_VIEWER__
#define __DOOM_EXAMPLE_MAP_VIEWER__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/gui/camera/CameraControllerAquynza.h"
#include "vsdk/toolkit/gui/camera/CameraControllerWalker.h"
#include "vsdk/toolkit/gui/GlutLabelImageProvider.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/RendererConfigurationController.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/physics/doom/DoomDemoPlayback.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomLineSideElevationRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomMapThingViewerRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomSectorFlatsRenderer.h"
#include "viewer/DoomMapBlockGridViewer.h"
#include "viewer/DoomMapLineViewer.h"
#include "viewer/DoomMapLeafViewer.h"
#include "viewer/DoomMapLineSegmentViewer.h"
#include "viewer/DoomMapNodeViewer.h"
#include "viewer/DoomMapSectorReachViewer.h"
#include "viewer/DoomMapSectorViewer.h"
#include "viewer/DoomMapVertexViewer.h"

class DoomDemo;
class DoomLineSideElevation;
class DoomLineSideElevationPart;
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
(`OpenGL1DoomMapThingViewerRenderer`), which flies with the keys and the mouse of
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

`selectThings` shows things of the map in its scene (`OpenGL1DoomMapThingViewerRenderer`):
all of them or one, as blocks of the shape and the color of their category
(yellow arrows for the starts of the players, red arrows for the monsters,
cyan stars for the destinations of the teleports...), in both modes: over
the scene in the free mode, and in it at the eyes of the player.
`unselectAllThings` removes them, and showing another map too.

`selectVertices` shows vertices of the map (`DoomMapVertexViewer`): all of
them or one, as white boxes from the lowest to the highest 3D vertex of each
one, with its index. It turns off everything of the configuration of the
renderer but the points, so that the map is only its vertices, red, over
black, and goes to the free mode with the camera in a plan view: orthogonal,
looking down, with the whole map framed, or the selected vertex in its center
with what is around it (Home frames it again). `pickVertexAt` gives the vertex
under the pointer there. Tab goes to the eyes of the player, where the
vertices and the boxes are seen in 3D, and back to the plan view.
`unselectAllVertices` gives back the configuration and the mode before it, and
showing another map or playing a demo too.

`selectLines` does the same with the lines of the map (`DoomMapLineViewer`):
all of them or one, as yellow frames with a line at each height of the floors
and the ceilings at its sides. The configuration keeps the points and the
wires, so that the edges of the 3D model are white lines and its vertices red
points; the numbers of the vertices are written over them, or only those of
the two vertices of the selected line, and the plan view frames that line with
what is around it. `pickLineAt` gives the line under the pointer, and
`unselectAllLines` gives back what was before. `selectLineSides` shows their
oriented edges instead, over the surfaces of the map without its wires and
points, which are the sides of the lines: each one with a mark into its
sector, which is at its right; one alone is drawn among the other edges of
its sector, which the plan view frames, and its wall is seen from the front,
with its textures, in the upper right corner (`DoomLineSideElevation`), in
both modes. `pickLineSideAt` also works at the eyes of the player, where it
gives the wall under the pointer.

`selectSectors` shows the sectors of the map (`DoomMapSectorViewer`): the
configuration keeps only the wires, so that the map is the white edges of its
3D model, and a sector alone is drawn with its surfaces, its floor, its
ceiling and the walls that face it, with their textures and without wires,
which the plan view frames with what is around it. With all of them selected
the whole map is framed. A sector alone also has its ceiling over its floor
in the upper left corner, each one with its name (`DoomSectorFlatsPainter`),
in both modes. `pickSectorAt` gives the sector of the surface under the
pointer, in the plan view and at the eyes of the player.

`selectNodes` shows the nodes of the BSP of the map (`DoomMapNodeViewer`)
in the same plan view, with the wires of the map as the sectors do: a node
alone has the sub sectors of its subtree drawn with their surfaces among the
wires of the rest of the map, and over them its figure
(`DoomBspNodePainter`), the frames of the boxes of its children, of the
colors of their boxes in the drawing of the tree (`DoomBspTreeLayout`), its
partition line clipped to the box of the vertices of the map and the arrow
of its direction from the square of its origin, and the view frames its
boxes with what is around them. With all of them selected the whole map is
framed, with the root of the tree drawn the same way, its number followed by
`(root)`, and its subtree, the whole map, with its surfaces.

`selectLeaves` shows the leaves of the BSP of the map, its sub sectors
(`DoomMapLeafViewer`), in the same plan view, with the wires of the map as
the nodes do: a leaf alone is drawn with its surfaces among the wires of the
rest of the map, and over it its figure (`DoomBspLeafPainter`): its walls,
the line segments of the leaf, in yellow with a mark into it, and its
openings, the edges that the partition lines of the nodes above it make, in
dashed cyan with the number of the node of each one, with its table (its
sector, its line segments and its openings) in the upper left corner; the
view frames it with what is around it. With all of them selected the whole
map is framed with its surfaces and every leaf over it, thin.
`pickLeafAt` gives the leaf of the surface under the pointer, in the plan
view and at the eyes of the player.

`selectLineSegments` shows the line segments of the BSP of the map, its
segs (`DoomMapLineSegmentViewer`), in the same plan view and with the same
configuration as the leaves: a line segment alone is drawn inside its leaf,
which the viewer of the leaves draws (its surfaces, its walls, its openings
and its table, where the row of the line segment is white), as an oriented
edge with a mark into the leaf and the numbers of its vertices, and its wall
is seen from the front in the upper right corner, in both modes: the wall of
the whole side of its line, with its textures, the span of the line segment
framed in white, the rest under a veil and the cuts of the BSP in cyan
(`DoomBspLineSegmentElevation`). With all of them selected the whole map is
framed with its surfaces and every line segment over it.
`pickLineSegmentAt` gives the line segment of the side where the pointer is,
near a line, in the plan view, and the one of the wall that is seen at the
eyes of the player.

`selectSectorReach` shows a cell of the REJECT matrix of the map, a pair of
sectors (`DoomMapSectorReachViewer`), in the same plan view and with the same
configuration as the sectors: both sectors with their surfaces among the
wires of the rest of the map, the sight line from the center of the first one
to the center of the second one, yellow, with their numbers at its ends, and
in the upper left corner the two sectors and what the bit of the pair says.
The view frames both sectors; with the matrix alone it frames the whole map.

`selectBlockGrid` shows the BLOCKMAP of the map (`DoomMapBlockGridViewer`)
in the same plan view, over the wires of the map: the grid of blocks of 128
map units with its origin, and the lines of every list, yellow the two sided
ones and red the one sided ones; or the block of an offset, or the blocks of
a list, veiled and framed in cyan, with the lines of their list, thick and
numbered, and the line of a selected word of the list in white. The HUD says
the size of the grid, or the blocks, their list and its lines.

The configuration of the plan view is set only when it is entered: what the
user changes then with the function keys (the surfaces, the textures) stays
while other elements of the same kind are selected. Vertices, lines, sides,
sectors, nodes, leaves, line segments and the cells of the REJECT matrix have
each their own. The sides, the sectors, the nodes, the leaves, the line
segments and the cells of the REJECT matrix also keep the mode: the plan view
is entered in the free mode, and the eyes of the player (Tab) stay while
other elements of the same kind are selected.

The liquids and the walls that change or scroll in the game do it here too,
with the tics of the clock that the host gives to `tick`; when nothing else
moves, `isFrameDue` says when there is something new to draw.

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
    @param keepsThePlan whether elements of the kind shown in the plan view
    will be selected in the new map, which keeps the configuration
    @return whether the WAD has a map with that name
    C++ port note: when the map can not be read, its message is in
    `getProblem` (the IOException of the cpp port), empty otherwise
    */
    BOOLEAN showMapNamed(const String& mapName, BOOLEAN keepsThePlan);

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
    Shows vertices of the map with a name, from above: all of them, or the one
    with an index among the vertices of the map; nothing when it is not the map
    shown or it has not that vertex. Selecting again what is selected leaves
    the view as it is
    @param vertex the index of the vertex, or -1 for all of them
    @return whether the vertices are shown
    */
    BOOLEAN selectVertices(const String& mapName, long vertex);

    /**
    The vertex of the map near a pixel of the plan view of the vertices; a
    vertex that only the 3D model has gets a note beside it instead, until the
    next call
    @param x from the left of the viewport, in its pixels
    @param y from the top of the viewport, in its pixels
    @return the index of the vertex among the vertices of the map, or -1 for none
    */
    long pickVertexAt(double x, double y);

    /**
    Removes the vertices shown, and goes back to the configuration and the mode
    before them
    */
    void unselectAllVertices();

    /**
    Shows lines of the map with a name, from above: all of them, or the one
    with an index among the lines of the map; nothing when it is not the map
    shown or it has not that line. Selecting again what is selected leaves the
    view as it is
    @param line the index of the line, or -1 for all of them
    @return whether the lines are shown
    */
    BOOLEAN selectLines(const String& mapName, long line);

    /**
    The line of the map near a pixel of the plan view of the lines; a line
    that only the 3D model has gets a note beside it instead, until the next
    call
    @param x from the left of the viewport, in its pixels
    @param y from the top of the viewport, in its pixels
    @return the index of the line among the lines of the map, or -1 for none
    */
    long pickLineAt(double x, double y);

    /**
    Removes the lines shown, and goes back to the configuration and the mode
    before them
    */
    void unselectAllLines();

    /**
    Shows sides of the lines of the map with a name, as oriented edges and
    from above: all of them, or the one with an index among the sides of the
    map; nothing when it is not the map shown or it has not that side.
    Selecting again what is selected leaves the view as it is, and selecting
    other sides at the eyes of the player stays there
    @param lineSide the index of the side, or -1 for all of them
    @return whether the sides are shown
    */
    BOOLEAN selectLineSides(const String& mapName, long lineSide);

    /**
    The side of a line of the map at a pixel while the sides are shown. In the
    plan view it is the one where the pixel is, near the line, or the other one
    of the line when that one is selected; with the notes of `pickLineAt`. At
    the eyes of the player it is the one of the wall that is seen at the pixel
    (`DoomMapWallPicker`), and none over a floor, a ceiling or the sky
    @param x from the left of the viewport, in its pixels
    @param y from the top of the viewport, in its pixels
    @return the index of the side among the sides of the map, or -1 for none
    */
    long pickLineSideAt(double x, double y);

    /**
    Removes the sides of the lines shown, and goes back to the configuration
    and the mode before them
    */
    void unselectAllLineSides();

    /**
    Shows sectors of the map with a name: the whole map as its wires, and the
    sector with an index with its surfaces, from above; all of them, framing
    the whole map, with -1; nothing when it is not the map shown or it has not
    that sector. Selecting again what is selected leaves the view as it is,
    and selecting other sectors at the eyes of the player stays there
    @param sector the index of the sector, or -1 for all of them
    @return whether the sectors are shown
    */
    BOOLEAN selectSectors(const String& mapName, long sector);

    /**
    The sector of the surface under a pixel while the sectors are shown, in
    the plan view and at the eyes of the player (`DoomMapWallPicker`); none
    over the sky
    @param x from the left of the viewport, in its pixels
    @param y from the top of the viewport, in its pixels
    @return the index of the sector among the sectors of the map, or -1 for none
    */
    long pickSectorAt(double x, double y);

    /**
    Removes the sectors shown, and goes back to the configuration and the mode
    before them
    */
    void unselectAllSectors();

    /**
    Shows nodes of the BSP of the map with a name, from above, over the wires
    of the map: the node with an index as its figure, framing the boxes of its
    children; all of them, framing the whole map with the root of the tree
    drawn, with -1; nothing when it is not the map shown or it has not that
    node. Selecting again what is selected leaves the view as it is, and
    selecting other nodes at the eyes of the player stays there
    @param node the index of the node, or -1 for all of them
    @return whether the nodes are shown
    */
    BOOLEAN selectNodes(const String& mapName, long node);

    /**
    Removes the nodes shown, and goes back to the configuration and the mode
    before them
    */
    void unselectAllNodes();

    /**
    Shows leaves of the BSP of the map with a name (its sub sectors), from
    above, over the wires of the map: the leaf with an index with its
    surfaces, its walls, its openings and its table, framing it; all of them,
    framing the whole map with its surfaces, with -1; nothing when it is not
    the map shown or it has not that leaf. Selecting again what is selected
    leaves the view as it is, and selecting other leaves at the eyes of the
    player stays there
    @param leaf the index of the leaf, or -1 for all of them
    @return whether the leaves are shown
    */
    BOOLEAN selectLeaves(const String& mapName, long leaf);

    /**
    The leaf of the BSP of the surface under a pixel while the leaves are
    shown, in the plan view and at the eyes of the player
    (`DoomMapWallPicker`); none over the sky
    @param x from the left of the viewport, in its pixels
    @param y from the top of the viewport, in its pixels
    @return the index of the leaf among the leaves of the map, or -1 for none
    */
    long pickLeafAt(double x, double y);

    /**
    Removes the leaves shown, and goes back to the configuration and the mode
    before them
    */
    void unselectAllLeaves();

    /**
    Shows line segments of the BSP of the map with a name (its segs), from
    above, over the wires of the map: the line segment with an index inside
    its leaf, with its wall in the HUD, framing the leaf; all of them,
    framing the whole map with its surfaces, with -1; nothing when it is not
    the map shown or it has not that line segment. Selecting again what is
    selected leaves the view as it is, and selecting other line segments at
    the eyes of the player stays there
    @param lineSegment the index of the line segment, or -1 for all of them
    @return whether the line segments are shown
    */
    BOOLEAN selectLineSegments(const String& mapName, long lineSegment);

    /**
    The line segment of the BSP at a pixel while the line segments are shown.
    In the plan view it is the one of the side of the nearest line where the
    pixel is, or the one of the other side when that one is selected, with
    the notes of `pickLineAt`; at the eyes of the player it is the one of the
    wall that is seen at the pixel (`DoomMapWallPicker`), and none over a
    floor, a ceiling or the sky
    @param x from the left of the viewport, in its pixels
    @param y from the top of the viewport, in its pixels
    @return the index of the line segment among the line segments of the map,
    or -1 for none
    */
    long pickLineSegmentAt(double x, double y);

    /**
    Removes the line segments shown, and goes back to the configuration and
    the mode before them
    */
    void unselectAllLineSegments();

    /**
    Shows a cell of the REJECT matrix of the map with a name, from above,
    over the wires of the map: the two sectors of the cell with their
    surfaces and the sight line between their centers, framing both, or the
    matrix alone, framing the whole map, with -1; nothing when it is not the
    map shown. Selecting again what is selected leaves the view as it is, and
    selecting other cells at the eyes of the player stays there
    @param from the sector where the monster is, the row of the cell, or -1
    for none
    @param to the sector of its target, the column of the cell, or -1 for none
    @return whether the matrix is shown
    */
    BOOLEAN selectSectorReach(const String& mapName, long from, long to);

    /**
    Removes the REJECT matrix shown, and goes back to the configuration and
    the mode before it
    */
    void unselectAllSectorReach();

    /**
    Shows the BLOCKMAP of the map with a name, from above, over the wires of
    the map: the whole grid with the lines of every list (block and list -1),
    the block of an offset or the blocks of a list with the lines of their
    list, framing them, and the line of a word of the list in white; nothing
    when it is not the map shown. Selecting again what is selected leaves the
    view as it is, and selecting other parts of the grid at the eyes of the
    player stays there
    @param block the block of a selected offset, or -1
    @param list the index of a selected list, in the order of the lump, or -1
    @param word the index of a selected word of the list, from its head, or -1
    @return whether the grid is shown
    */
    BOOLEAN selectBlockGrid(const String& mapName, long block, long list, long word);

    /**
    Removes the BLOCKMAP shown, and goes back to the configuration and the
    mode before it
    */
    void unselectAllBlockGrid();

    /**
    The name of the map shown
    */
    const String& getMapName() const;

    /**
    Goes on with a paused demo, from its tic
    */
    void resumeDemo();

    /**
    Whether a demo is paused
    */
    BOOLEAN isDemoPaused() const;

    /**
    Whether the player walks with a demo, which is not paused and has not ended
    */
    BOOLEAN isDemoPlaying() const;

    /**
    The seconds from the start of the demo shown to its tic, or 0
    */
    double getDemoSeconds() const;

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
    /**
    True in `GAME_MODE`, where the camera moves with the time, while a demo
    plays, and when the images that are seen change with the time
    */
    BOOLEAN isAnimated() const;
    /**
    Whether a frame drawn at a time, in seconds, is not as the last one: always
    when the player walks, and else at the tics that change the images
    */
    BOOLEAN isFrameDue(double currentTime) const;
    /**
    Runs the tics of the player and of the animations that are due at a time,
    in seconds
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

    /// The kinds of the plan view, each one with its own configuration
    enum {
        PLAN_OF_VERTICES = 0, PLAN_OF_LINES = 1, PLAN_OF_LINE_SIDES = 2, PLAN_OF_SECTORS = 3, PLAN_OF_NODES = 4,
        PLAN_OF_LEAVES = 5, PLAN_OF_LINE_SEGMENTS = 6, PLAN_OF_SECTOR_REACH = 7, PLAN_OF_BLOCK_GRID = 8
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
    OpenGL1DoomMapThingViewerRenderer things;
    /// The selected vertices of the map
    DoomMapVertexViewer vertices;
    /// The selected lines of the map
    DoomMapLineViewer lines;
    /// The selected sectors of the map
    DoomMapSectorViewer sectors;
    /// The wall of the selected side of a line, seen from the front in the HUD, owned, or NULL
    DoomLineSideElevation* elevation;
    GlutLabelImageProvider labelImageProvider;
    OpenGL1DoomLineSideElevationRenderer elevationRenderer;
    /// The flats of the selected sector, in the HUD
    OpenGL1DoomSectorFlatsRenderer flatsRenderer;
    /// The selected nodes of the BSP of the map, after the provider of its labels
    DoomMapNodeViewer nodes;
    /// The selected leaves of the BSP of the map, after the provider of its labels
    DoomMapLeafViewer leaves;
    /// The selected line segments, inside their leaves, with the wall of one in the HUD, after the provider of its
    /// labels
    DoomMapLineSegmentViewer segs;
    /// The REJECT matrix, with the two sectors of its chosen cell, after the provider of its labels
    DoomMapSectorReachViewer reach;
    /// The BLOCKMAP, with its selected blocks and their lines, after the provider of its labels
    DoomMapBlockGridViewer blockGrid;
    /// The tic of the animations of the images, from the clock of the host
    long animationTic;
    /// What the viewer goes back to when none of its vertices, lines, their sides, sectors, nodes, leaves or line
    /// segments, nor its REJECT matrix or its BLOCKMAP, are selected any more, while hasBeforePlan
    RendererConfiguration qualityBeforePlan;
    long modeBeforePlan;
    /// What the plan view was entered for: PLAN_OF_VERTICES, PLAN_OF_LINES, PLAN_OF_LINE_SIDES, PLAN_OF_SECTORS,
    /// PLAN_OF_NODES, PLAN_OF_LEAVES, PLAN_OF_LINE_SEGMENTS, PLAN_OF_SECTOR_REACH or PLAN_OF_BLOCK_GRID
    long planBeforePlan;
    BOOLEAN hasBeforePlan;
    /// Whether the plan view is as it was framed: the camera was not moved since then
    BOOLEAN planFramed;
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
    /// Whether vertices, lines, sides, sectors, nodes, leaves, line segments or the REJECT matrix of the map are
    /// shown, alone and from above
    BOOLEAN isInThePlan() const;
    /**
    Keeps the configuration and the mode to go back to, and leaves in the
    configuration of the renderer only what the plan view of a kind shows: the
    points for the vertices, the points and the wires for the lines, the
    surfaces for the sides of the lines, and the wires for the sectors (whose
    selected sector has its surfaces anyway), for the nodes, for the leaves,
    for the line segments and for the REJECT matrix (whose two sectors have
    their surfaces anyway). In the plan view of the same kind it leaves the
    configuration as the user has it
    @return whether the plan view of the kind was entered now, from another one
    or from outside the plan view
    */
    BOOLEAN enterThePlan(long plan);
    void forgetTheElevation();
    static long ticOf(double currentTime);
    BOOLEAN isWalking() const;
    /// Whether the images of the surfaces of the map are seen
    BOOLEAN showsImages() const;
    /// The parts of the wall in the HUD, of the selected side or of the side of the selected line segment, or NULL
    const ArrayList<DoomLineSideElevationPart>* partsOfTheHud() const;
    /// Whether a wall that scrolls is seen, in the map, in its selected sector, node, leaf, line segment or pair of
    /// sectors or in the HUD
    BOOLEAN hasScrollingImages() const;
    /// Whether an image made of several frames is seen, in the map, in its selected sector, node, leaf, line segment
    /// or pair of sectors or in the HUD
    BOOLEAN hasAnimatedImages() const;
    /// Removes the vertices, the lines, their sides, the sectors, the nodes, the leaves, the line segments or the
    /// REJECT matrix shown, and places the camera of the mode before them
    void leaveThePlan();
    /**
    Removes the vertices, the lines, their sides, the sectors, the nodes, the
    leaves, the line segments or the REJECT matrix shown, with the
    configuration and the mode before them, without placing the camera
    @return whether there were any shown
    */
    BOOLEAN forgetThePlan();
    /// The plan view is not the framed one after its camera moves
    void noteTheMove(BOOLEAN moved);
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

inline const String& DoomMapViewer::getProblem() const
{
    return problem;
}

#endif
