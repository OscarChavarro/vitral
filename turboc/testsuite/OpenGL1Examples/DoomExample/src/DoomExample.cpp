#include <stdio.h>
#include <stdlib.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Loader.h"
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/GlutLabelImageProvider.h"
#include "vsdk/toolkit/gui/GlutSystem.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandFilePoller.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerController.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerListener.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerRequestFileWriter.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerBlockGridSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerColorMapSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerDemoSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerElementPath.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLineSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLineSideSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLeafSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLineSegmentSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerNodeSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerSectorSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPaletteSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerTextureSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerThingSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerVertexSelection.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomDemoPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadLump.h"
#include "vsdk/toolkit/io/image/VgaFontPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomColorMapPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPalettePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextScreenPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureCompositionPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureLumpPersistence.h"
#include "vsdk/toolkit/io/sound/doom/DoomSoundLumpPersistence.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/font/VgaFont.h"
#include "vsdk/toolkit/media/doom/DoomColorMaps.h"
#include "vsdk/toolkit/media/doom/DoomTextScreen.h"
#include "vsdk/toolkit/media/doom/DoomTextureComposition.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"
#include "vsdk/toolkit/media/doom/DoomSoundLump.h"
#include "vsdk/toolkit/physics/doom/DoomDemo.h"
#include "vsdk/toolkit/physics/doom/DoomPlayerMotion.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomColorMapRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomTextureCompositionRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomTextureLumpRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1RGBColorPaletteRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1VgaTextScreenDumpRenderer.h"
#include "vsdk/toolkit/render/raster/VgaTextScreenDump.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "options/DoomExampleOptions.h"
#include "viewer/DoomMapViewer.h"
#include "viewer/DoomSoundBar.h"

/*
A window that shows the maps of a WAD file with `DoomMapViewer`:

    DoomExample [--map NAME] [--sky FLAT] [--sky-texture NAME] [--select PATH]
                [--select-type TYPE] [--commands FILE] [--requests FILE]
                [-geometry WxH+X+Y] [-title TEXT] [-display NAME] [-iconic]
                [FILE.wad]

(`--help` lists the options, `DoomExampleOptions`; the window takes the
window system options, `WindowSystemOptions`.)

- `FILE.wad`: the WAD file; without it, `etc/wad/doom.wad`. VITRAL has no
  WAD files: copy yours to `etc/wad` (doom.wad, or freedoom1.wad of Freedoom,
  https://freedoom.github.io/).
- `--map NAME`: the first map to show (E1M1, MAP01); without it, the first
  map of the file.
- `--sky FLAT`: the flat of the ceilings of the sky, which are not drawn;
  F_SKY1 without it (Hexen: F_SKY, Strife: F_SKY001).
- `--sky-texture NAME`: the sky texture of every map; without it, the one
  of the Doom engine for each map (Strife: SKYMNT02).
- `--select PATH`, `--select-type TYPE`: a `selectElement` command applied
  at start, such as `--select 'wad.contents.PLAYPAL.palette[3].color[12]'`.
- `--commands FILE`: polls the file for `GuiViewerCommand` lines.
- `--requests FILE`: appends the `GuiViewerRequest` lines of the window to
  the file (`GuiViewerRequestFileWriter`).

As a `GuiViewerController`, the window shows the elements its host selects
(the paths of `DoomViewerElementPath`, where the maps are in the folder
`Levels` of `contents`: `wad.contents.Levels.E1M1.Bsp2D.nodes.node[237]`): a
palette of PLAYPAL, or one of its
colors, is drawn over the map by `OpenGL1RGBColorPaletteRenderer`, with two
white triangles that point to the selected color. COLORMAP, or one of its
light maps, is drawn by `OpenGL1DoomColorMapRenderer`: a palette A and the
palette B that the map gives it, where A is the palette of
`setColorMapPalette`, the first one of PLAYPAL until the host chooses
another. ENDOOM (a lump of type `DoomTextScreen`) is drawn as the VGA shows
it by `OpenGL1VgaTextScreenDumpRenderer`: the image of its
`VgaTextScreenDump` with the 8 x 16 font of the IBM VGA
(`etc/fonts/ibmVga8x16.f16`, read the first time), scaled by the largest
whole factor that fits in the window and with the nearest pixel. A texture,
a flat of `FlatTextures`, a patch of the walls of `WallTextures`, a sprite of
`Sprites`, a picture of the HUD or the GUI of the game, of `HUD` or `GUI`, or
a character of the font of the messages, of `FONT` (its lump or anything
inside it), is drawn over whatever the window shows by
`OpenGL1DoomTextureLumpRenderer`, in the colors of the first palette of
PLAYPAL: at its own size in the upper right corner, under its name, its kind
and its size in pixels and in bytes, when it takes part in an animation of
the engine its animation under it, playing at 35 tics per second with its
frames (`DoomTextureLumpPersistence`; for a sprite, the frames of its sprite
seen from its angle, placed by their origin), and the same picture enlarged by the
largest whole factor that fits in the rest of the window, at the left. A
wall texture that TEXTURE1 or TEXTURE2 defines, in `Patches` (`texture[k]` or
anything inside it, its `offset[k]`, or the lump for its first one), is drawn
the same way by `OpenGL1DoomTextureCompositionRenderer`: the texture with each
of its patches inside a frame of its color, and the patches taken apart beside
it or under it, with their names, their indexes in PNAMES and their origins; a
`patch[p]` of it has white and wider frames. A
sound of `Sounds` (its lump or anything inside it), digitized or of the PC
speaker, has at the bottom of the window the bar of a media player made in 3D
(`MediaPlayerBar`, drawn by `OpenGL1MediaPlayerBarRenderer`): the button that
plays and pauses, the timeline with its knob and the button that stops, with
the name, the format, the position and the state at its right. The pointer
over the bar is for the bar. This port has no audio devices yet, so the sound
is played in silence; any other selection removes the bar. The things
of a map (its array `things`, of type `DoomMapThing[]`) are shown in its
scene, and one of them (`thing[k]` or one of its fields) alone
(`DoomMapViewer::selectThings`): blocks of the shape and the color of their
category, standing on the floor and facing their angle, in both modes of the
camera. A demo (a lump of type `DoomDemo`, or its array of commands) plays with
`DoomMapViewer::playDemo`: the map of the demo, at the eyes of the player,
which walks with the commands of the demo, with the demo and its tic in the
title; one of its commands pauses it after the tic of that command
(`DoomMapViewer::pauseDemoAt`), so that going from command to command moves
the player tic by tic, forward or back; the demo, its commands or another
element of the same lump go on from there (`resumeDemo`). The vertices of a
map (its array `vertices`, of type `Vector2Di[]`), or one of them
(`vertex[k]` or one of its fields), are shown from above with an orthogonal
camera, as red points with a white box from the lowest to the highest 3D
vertex of each selected one and its index (`DoomMapViewer::selectVertices`);
a click near a vertex there asks the host to select it
(`selectElementRequested`; without a listener the window selects it), and
near a vertex that only the 3D model has writes a note beside it. The lines of
a map (its array `lineDefs`, of type `DoomLine[]`), or one of them
(`lineDef[k]` or one of its fields), are shown in the same way, in yellow over
the white edges of the 3D model (`DoomMapViewer::selectLines`), and a click
near a line asks the host to select it. The sides of the lines (the array
`sideDefs`, of type `DoomLineSide[]`), or one of them (`sideDef[k]` or one of
its fields), are shown as oriented edges, each one with a mark into its
sector, and one of them among the edges of its sector
(`DoomMapViewer::selectLineSides`), with its wall seen from the front, with
its textures, in the upper right corner; a click asks the host for the side of
the line where the pointer is, and at the eyes of the player for the side of
the wall under it. The sectors of a map (its array `sectors`, of type
`DoomSector[]`) are shown as the wires of its 3D model from above, and one of
them (`sector[k]` or one of its fields) with its floor, its ceiling and the
walls that face it, with their textures, among those wires, and its ceiling
over its floor in the upper left corner (`DoomMapViewer::selectSectors`); a
click asks the host for the sector of the surface under the pointer, in the
plan view and at the eyes of the player. One node of the BSP of a map
(`node[k]` of its array `nodes`, of type `DoomBspNode[]`, or one of its
fields) is drawn over the wires of the map from above, with the sub sectors
of its subtree with their surfaces (`DoomMapViewer::selectNodes`): the frames
of the boxes of its children, of the colors of their boxes in the drawing of
the tree, with `right:` and `left:` and their children, its partition line
clipped to the box of the vertices of the map, and the arrow of its direction
from the square of its origin; selecting the whole array frames the map and
draws the root of the tree the same way. One leaf of the BSP, a sub sector
(`subSector[k]` of its array `subSectors`, of type `DoomBspLeaf[]`, or one of
its fields), is drawn with its surfaces among the wires of the map from above
(`DoomMapViewer::selectLeaves`): its walls in yellow, its openings, which the
partition lines of the nodes above it make, in dashed cyan, and its table in
the upper left corner; selecting the whole array draws every leaf over the
whole map. A click asks the host for the leaf of the surface under the
pointer, in the plan view and at the eyes of the player. Selecting one line
segment of the BSP, a seg (`seg[k]` of its array `segs`, of type
`DoomBspLineSegment[]`, or one of its fields), draws it inside its leaf, as
the leaves are drawn, as an oriented edge with a mark into the leaf
(`DoomMapViewer::selectLineSegments`), with the wall of the side of its line
in the upper right corner and the span of the line segment framed on it;
selecting the whole array draws every line segment over the whole map. A
click asks the host for the line segment of the side where the pointer is,
near a line, in the plan view, and for the one of the wall under the pointer
at the eyes of the player. Selecting the REJECT matrix of a map (`reject`, of
type `DoomSectorReachRejectionTable`) shows the cell of `setSectorReachPair`,
a pair of sectors, when the host chose one in that map
(`DoomMapViewer::selectSectorReach`): both sectors with their surfaces among
the wires of the map from above, the sight line between their centers in
yellow with their numbers, and in the upper left corner the two sectors and
what the bit of the pair says; with no cell chosen it shows the wires of the
whole map. Selecting the BLOCKMAP of a map (`blockMap`, of type
`DoomLineBlockGrid`, its `header`, `offsets` or `lists`) shows its grid over
the wires of the map from above, with the lines of every list; an `offset[k]`
shows the block k, and a `list[j]` (or one of its words) the blocks that
point to it, with the lines of the list (`DoomMapViewer::selectBlockGrid`).
Any other
selection removes them, and stops the demo. A map (its lump, such as
`wad.contents.Levels.E1M3`, or any element inside it) is shown
(`DoomMapViewer::showMapNamed`), unless a demo plays.

The player walks on the map, without a game: no weapon, no doors that open,
no exits; it goes through the lines with a sector behind them (the doors),
and only the one sided walls stop it. Page Down and Page Up change the map,
going round; Shift-2 and Shift-1 go to the next and the previous map, and
stop at the last and the first one. The function keys change the
configuration of the renderer (F8 or T: textures). Tab goes to the free
camera over the map, where a yellow arrow shows where the player is and
where it looks. Escape asks the host to select nothing, through the
`GuiViewerListener` of `setGuiViewerListener` (the file of `--requests`);
without a listener it ends the program.

C++ port of the DoomExample of the cpp port (OpenGL 4, GLFW), with GLUT and
the OpenGL 1 renderers, as the MD2Example of this port. C++ port notes:
without exceptions (Turbo C++ 3.0), the viewer reports what it could not
read (`DoomMapViewer::getProblem`); the frames of the walk come from a GLUT
timer, 70 times per second, instead of the wait with a timeout of GLFW. The
same timer asks the viewer whether the images that change with the time have
something new to draw (`DoomMapViewer::isFrameDue`), and draws only then.
*/

static const int WINDOW_WIDTH = 960;
static const int WINDOW_HEIGHT = 600;
/// The frames per second while the camera moves: twice the tics of the engine
static const int FRAME_MILLISECONDS = 1000 / 70;
/// The font of the screens of text, relative to the directory of this program
static const char *const VGA_FONT_FILE = "../../../../etc/fonts/ibmVga8x16.f16";

static void
reportError(const String &message)
{
    Logger::reportMessage("DoomExample", Logger::ERROR, "DoomExample", message);
}

/// The milliseconds between two polls of the file of commands
static const int POLL_MILLISECONDS = 100;
/// How far the pointer goes between its press and its release in a click, in pixels
static const double CLICK_DISTANCE = 4.0;

/**
The GLUT window, which forwards its events to the viewer, and draws over the
map what its host selects
*/
class DoomExampleApp : public GuiViewerController {
private:
    DoomMapViewer *viewer;
    BOOLEAN titleFollowsViewer;
    String wadFile;
    GlutLabelImageProvider labelImageProvider;
    OpenGL1RGBColorPaletteRenderer paletteRenderer;
    OpenGL1DoomColorMapRenderer colorMapRenderer;
    OpenGL1VgaTextScreenDumpRenderer textScreenRenderer;
    OpenGL1DoomTextureLumpRenderer textureLumpRenderer;
    OpenGL1DoomTextureCompositionRenderer textureCompositionRenderer;
    DoomSoundBar soundBar;
    GuiViewerCommandQueue commandQueue;
    GuiViewerCommandFilePoller *poller;
    int lastPollMilliseconds;
    GuiViewerListener *listener;
    GuiViewerRequestFileWriter *requestWriter;
    WadDirectory *directory;
    // The last selection the host sent
    BOOLEAN requested;
    String requestElementName;
    String requestType;
    // C++ port note: Java keeps the palettes, the light maps and the screens
    // of every lump read; here, those of the lump read last
    String paletteLump;
    ArrayList<RGBColorPalette *> palettes;
    const RGBColorPalette *hudPalette;
    String hudName;
    int hudColor;
    String colorMapLump;
    DoomColorMaps *colorMaps;
    // The palette A of the light maps: a palette of a lump of palettes
    String colorMapPaletteLump;
    long colorMapPaletteIndex;
    // The cell of the REJECT matrix of a map chosen by the host, while hasSectorReachPair
    String sectorReachPairLump;
    long sectorReachPairFrom;
    long sectorReachPairTo;
    BOOLEAN hasSectorReachPair;
    const RGBColorPalette *hudOriginal;
    const DoomColorMap *hudColorMap;
    String textScreenLump;
    VgaTextScreenDump *textScreen;
    BOOLEAN textScreenShown;
    VgaFont *vgaFont;
    // C++ port note: Java keeps the textures of every lump read; here, the one read last
    String textureLumpName;
    DoomTextureLump *textureLump;
    BOOLEAN textureLumpShown;
    /// The step of the animation of the texture drawn last, to draw again when it changes
    long textureLumpStep;
    // C++ port note: Java keeps the wall textures of TEXTURE1 and TEXTURE2 read; here, the one read last
    DoomTextureComposition *textureComposition;
    BOOLEAN textureCompositionShown;
    long selectedPatch;
    // C++ port note: Java keeps the sounds of every lump read; here, the one read last
    String soundLumpName;
    DoomSoundLump *soundLump;
    // The demos of every lump read (NULL for one that is not a demo of Doom),
    // which live while their play lasts
    ArrayList<String> demoLumps;
    ArrayList<DoomDemo *> demos;
    int width;
    int height;
    /// Whether the main button was pressed and the pointer is still near there
    BOOLEAN pressed;
    int pressedX;
    int pressedY;

    DoomExampleApp(const DoomExampleApp &other);
    DoomExampleApp &operator=(const DoomExampleApp &other);

public:
    /**
    @param inTitleFollowsViewer whether the title of the window is the one of
    the viewer (the map shown), FALSE when `-title` gives it
    */
    explicit DoomExampleApp(BOOLEAN inTitleFollowsViewer):
        viewer(NULL), titleFollowsViewer(inTitleFollowsViewer), wadFile(), labelImageProvider(),
        paletteRenderer(&labelImageProvider), colorMapRenderer(&labelImageProvider), textScreenRenderer(),
        textureLumpRenderer(&labelImageProvider), textureCompositionRenderer(&labelImageProvider),
        soundBar(&labelImageProvider), commandQueue(), poller(NULL), lastPollMilliseconds(0), listener(NULL),
        requestWriter(NULL),
        directory(NULL), requested(FALSE), requestElementName(), requestType(), paletteLump(), palettes(),
        hudPalette(NULL), hudName(), hudColor(-1), colorMapLump(), colorMaps(NULL), colorMapPaletteLump("PLAYPAL"),
        colorMapPaletteIndex(0), sectorReachPairLump(), sectorReachPairFrom(-1), sectorReachPairTo(-1),
        hasSectorReachPair(FALSE), hudOriginal(NULL), hudColorMap(NULL), textScreenLump(), textScreen(NULL),
        textScreenShown(FALSE), vgaFont(NULL), textureLumpName(), textureLump(NULL), textureLumpShown(FALSE),
        textureLumpStep(-1), textureComposition(NULL), textureCompositionShown(FALSE), selectedPatch(-1),
        soundLumpName(), soundLump(NULL), demoLumps(), demos(), width(WINDOW_WIDTH),
        height(WINDOW_HEIGHT), pressed(FALSE), pressedX(0), pressedY(0)
    {
    }

    virtual void selectElement(const String &elementName, const String &type)
    {
        requested = TRUE;
        requestElementName = elementName;
        requestType = type;
        applyRequest();
    }

    virtual void unselectAllElements()
    {
        requested = FALSE;
        applyRequest();
    }

    virtual void setGuiViewerListener(GuiViewerListener *inListener)
    {
        listener = inListener;
    }

    /**
    Chooses the palette A that the light maps are applied to.
    @param lump the name of a lump of palettes, such as `"PLAYPAL"`
    @param palette the index of the palette in the lump
    */
    void setColorMapPalette(const String &lump, long palette)
    {
        colorMapPaletteLump = lump;
        colorMapPaletteIndex = palette;
        applyRequest();
    }

    /**
    Chooses the cell of the REJECT matrix of a map that its selection shows: a pair of different sectors.
    @param lump the name of the lump of the map, such as `"E1M1"`
    @param from the sector where the monster is, the row of the cell
    @param to the sector of its target, the column of the cell
    */
    void setSectorReachPair(const String &lump, long from, long to)
    {
        sectorReachPairLump = lump;
        sectorReachPairFrom = from;
        sectorReachPairTo = to;
        hasSectorReachPair = TRUE;
        applyRequest();
    }

    void updateTitle()
    {
        if ( titleFollowsViewer ) {
            glutSetWindowTitle(viewer->getTitle().c_str());
        }
    }

    ~DoomExampleApp()
    {
        long k;

        delete viewer;
        delete poller;
        delete requestWriter;
        delete directory;
        releasePalettes();
        delete colorMaps;
        delete textScreen;
        delete vgaFont;
        delete textureLump;
        delete textureComposition;
        soundBar.showSound(NULL);
        delete soundLump;
        for ( k = 0; k < demos.size(); k++ ) {
            delete demos.get(k);
        }
    }

    GuiViewerCommandQueue *getCommandQueue()
    {
        return &commandQueue;
    }

    BOOLEAN start(const DoomExampleOptions &options)
    {
        if ( !OpenGL1Loader::load() ) {
            reportError("Failed to load OpenGL 1");
            return FALSE;
        }
        viewer = new DoomMapViewer(options.getWadFile(), options.getMapName(), options.getSkyFlat(),
                                   options.getSkyTexture());
        if ( viewer == NULL ) {
            return FALSE;
        }
        if ( !viewer->getProblem().isEmpty() ) {
            String message("Input/Output error: ");

            message += viewer->getProblem();
            message += ". VITRAL has no WAD files: copy yours to etc/wad";
            reportError(message);
            return FALSE;
        }
        wadFile = options.getWadFile();
        if ( !options.getSelectPath().isEmpty() ) {
            commandQueue.push(GuiViewerCommand::selectElement(options.getSelectPath(), options.getSelectType()));
        }
        if ( !options.getCommandsFile().isEmpty() ) {
            poller = new GuiViewerCommandFilePoller(options.getCommandsFile());
        }
        if ( !options.getRequestsFile().isEmpty() ) {
            requestWriter = new GuiViewerRequestFileWriter(options.getRequestsFile());
            setGuiViewerListener(requestWriter);
        }
        updateTitle();
        return TRUE;
    }

    void display()
    {
        commandQueue.applyPending(this);
        viewer->display();
        if ( !viewer->getDemoName().isEmpty() ) {
            updateTitle();
        }
        if ( hudPalette != NULL ) {
            paletteRenderer.draw(hudPalette, hudName, hudColor, 0, 0, width, height);
        }
        if ( hudOriginal != NULL && hudColorMap != NULL ) {
            colorMapRenderer.draw(hudOriginal, hudColorMap, 0, 0, width, height);
        }
        if ( textScreenShown && vgaFont != NULL ) {
            textScreenRenderer.draw(textScreen, vgaFont, 0, 0, width, height);
        }
        drawTextureLump();
        drawTextureComposition();
        soundBar.draw(width, height);
        glutSwapBuffers();
    }

    void reshape(int inWidth, int inHeight)
    {
        width = inWidth;
        height = inHeight;
        viewer->reshape(inWidth, inHeight);
        glutPostRedisplay();
    }

    /**
    In GAME_MODE and while a demo plays the player moves with the time: a
    frame at least each tic of the engine. When only the images of the map
    change, a frame at the tics that change them
    */
    void frame()
    {
        const int now = glutGet(GLUT_ELAPSED_TIME);

        if ( poller != NULL && now - lastPollMilliseconds >= POLL_MILLISECONDS ) {
            lastPollMilliseconds = now;
            poller->poll(&commandQueue);
            if ( poller->getLastStatus() != PERSISTENCE_OK ) {
                Logger::reportMessage("DoomExample", Logger::WARNING, "DoomExample",
                                      String("Cannot read the commands of \"") + poller->getFileName() + "\"");
            }
            if ( commandQueue.applyPending(this) > 0 ) {
                glutPostRedisplay();
            }
        }
        if ( viewer->isAnimated() ) {
            const double time = glutGet(GLUT_ELAPSED_TIME) / 1000.0;

            if ( viewer->isFrameDue(time) ) {
                viewer->tick(time);
                glutPostRedisplay();
            }
        }
        if ( textureLumpStepAt(glutGet(GLUT_ELAPSED_TIME) / 1000.0) != textureLumpStep ||
             soundBar.getController()->isAnimated() ) {
            glutPostRedisplay();
        }
    }

    void keyPressed(const KeyEvent &event)
    {
        if ( event.getKeycode() == KeyEvent::KEY_ESC ) {
            if ( listener != NULL ) {
                listener->unselectAllElementsRequested();
                return;
            }
            close();
        }
        if ( !viewer->keyPressed(event) ) {
            String message("Input/Output error: ");

            message += viewer->getProblem();
            reportError(message);
        }
        updateTitle();
        glutPostRedisplay();
    }

    void keyReleased(const KeyEvent &event)
    {
        viewer->keyReleased(event);
        glutPostRedisplay();
    }

    void mouse(int button, int state, int x, int y)
    {
        int direction;

        if ( GlutSystem::isWheelButton(button, &direction) ) {
            if ( state == GLUT_DOWN ) {
                viewer->mouseWheelMoved(GlutSystem::glut2vsdkWheelEvent(0, direction, x, y));
                glutPostRedisplay();
            }
            return;
        }
        GlutSystem::updateMouseButtonsState(button, state);
        if ( soundBarTakes(GlutSystem::glut2vsdkMouseEvent(button, state, x, y), state) ) {
            pressed = FALSE;
            glutPostRedisplay();
            return;
        }
        if ( state == GLUT_DOWN ) {
            pressed = button == GLUT_LEFT_BUTTON;
            pressedX = x;
            pressedY = y;
            viewer->mousePressed(GlutSystem::glut2vsdkMouseEvent(button, state, x, y));
        }
        else {
            const MouseEvent event = GlutSystem::glut2vsdkMouseEvent(button, state, x, y);

            viewer->mouseReleased(event);
            viewer->mouseClicked(event);
            forgetThePressAwayFrom(x, y);
            if ( pressed && button == GLUT_LEFT_BUTTON ) {
                pickElement(x, y);
            }
            pressed = FALSE;
        }
        glutPostRedisplay();
    }

    void motion(int x, int y, BOOLEAN dragged)
    {
        MouseEvent event = GlutSystem::glut2vsdkMotionEvent(x, y);

        forgetThePressAwayFrom(x, y);
        if ( dragged ? soundBar.getController()->processMouseDraggedEvent(event) :
             soundBar.getController()->processMouseMovedEvent(event) ) {
            glutPostRedisplay();
            return;
        }
        if ( dragged ) {
            event.setModifiers(GlutSystem::getMouseButtonsDownMask());
            viewer->mouseDragged(event);
        }
        else {
            viewer->mouseMoved(event);
        }
        glutPostRedisplay();
    }

    void close()
    {
        paletteRenderer.disposeGlResources();
        colorMapRenderer.disposeGlResources();
        textScreenRenderer.disposeGlResources();
        textureLumpRenderer.disposeGlResources();
        textureCompositionRenderer.disposeGlResources();
        soundBar.disposeGlResources();
        viewer->dispose();
        delete viewer;
        viewer = NULL;
        GlutSystem::releaseResources();
        // Classic GLUT never returns from its main loop
        exit(0);
    }

private:
    /// Gives a button pressed or released to the bar of a sound first, and tells if it was for it
    BOOLEAN soundBarTakes(const MouseEvent &event, int state)
    {
        return state == GLUT_DOWN ? soundBar.getController()->processMousePressedEvent(event) :
            soundBar.getController()->processMouseReleasedEvent(event);
    }

    void forgetThePressAwayFrom(int x, int y)
    {
        const double dx = (double)x - pressedX;
        const double dy = (double)y - pressedY;

        if ( dx * dx + dy * dy > CLICK_DISTANCE * CLICK_DISTANCE ) {
            pressed = FALSE;
        }
    }

    /**
    Asks the host to select the vertex, the line, the side of a line or the
    line segment of the BSP near the pointer, or the sector or the leaf of the
    BSP under it; without a host, selects it
    */
    void pickElement(int x, int y)
    {
        const long vertex = viewer->pickVertexAt(x, y);
        const long line = viewer->pickLineAt(x, y);
        const long lineSide = viewer->pickLineSideAt(x, y);
        const long sector = viewer->pickSectorAt(x, y);
        const long leaf = viewer->pickLeafAt(x, y);
        const long lineSegment = viewer->pickLineSegmentAt(x, y);

        if ( vertex >= 0 ) {
            requestElement(DoomViewerElementPath::pathOfVertex(viewer->getMapName(), vertex),
                           String(DoomViewerElementPath::VERTEX_TYPE));
        }
        else if ( line >= 0 ) {
            requestElement(DoomViewerElementPath::pathOfLine(viewer->getMapName(), line),
                           String(DoomViewerElementPath::LINE_TYPE));
        }
        else if ( lineSide >= 0 ) {
            requestElement(DoomViewerElementPath::pathOfLineSide(viewer->getMapName(), lineSide),
                           String(DoomViewerElementPath::LINE_SIDE_TYPE));
        }
        else if ( sector >= 0 ) {
            requestElement(DoomViewerElementPath::pathOfSector(viewer->getMapName(), sector),
                           String(DoomViewerElementPath::SECTOR_TYPE));
        }
        else if ( leaf >= 0 ) {
            requestElement(DoomViewerElementPath::pathOfLeaf(viewer->getMapName(), leaf),
                           String(DoomViewerElementPath::LEAF_TYPE));
        }
        else if ( lineSegment >= 0 ) {
            requestElement(DoomViewerElementPath::pathOfLineSegment(viewer->getMapName(), lineSegment),
                           String(DoomViewerElementPath::LINE_SEGMENT_TYPE));
        }
    }

    void requestElement(const String &path, const String &type)
    {
        if ( listener == NULL ) {
            selectElement(path, type);
        }
        else {
            listener->selectElementRequested(path, type);
        }
    }

    /**
    Shows what the last selection names
    */
    void applyRequest()
    {
        DoomViewerVertexSelection *selectedVertices = NULL;
        DoomViewerLineSelection *selectedLines = NULL;
        DoomViewerLineSideSelection *selectedLineSides = NULL;
        DoomViewerSectorSelection *selectedSectors = NULL;
        DoomViewerNodeSelection *selectedNodes = NULL;
        DoomViewerLeafSelection *selectedLeaves = NULL;
        DoomViewerLineSegmentSelection *selectedLineSegments = NULL;
        String reach;
        DoomViewerBlockGridSelection *blockGrid = NULL;

        applyPalette();
        applyColorMap();
        applyTextScreen();
        applyTextureLump();
        applyTextureComposition();
        applySound();
        if ( requested ) {
            selectedVertices = DoomViewerElementPath::vertexOf(requestElementName, requestType);
            selectedLines = DoomViewerElementPath::lineOf(requestElementName, requestType);
            selectedLineSides = DoomViewerElementPath::lineSideOf(requestElementName, requestType);
            selectedSectors = DoomViewerElementPath::sectorOf(requestElementName, requestType);
            selectedNodes = DoomViewerElementPath::nodeOf(requestElementName, requestType);
            selectedLeaves = DoomViewerElementPath::leafOf(requestElementName, requestType);
            selectedLineSegments = DoomViewerElementPath::lineSegmentOf(requestElementName, requestType);
            reach = DoomViewerElementPath::sectorReachRejectionOf(requestElementName, requestType);
            blockGrid = DoomViewerElementPath::blockGridOf(requestElementName, requestType);
        }
        if ( selectedVertices == NULL ) {
            viewer->unselectAllVertices();
        }
        // Going from the lines to their sides or back stays in the plan view, with the configuration of the other one
        if ( selectedLines == NULL && selectedLineSides == NULL ) {
            viewer->unselectAllLines();
            viewer->unselectAllLineSides();
        }
        if ( selectedSectors == NULL ) {
            viewer->unselectAllSectors();
        }
        if ( selectedNodes == NULL ) {
            viewer->unselectAllNodes();
        }
        if ( selectedLeaves == NULL ) {
            viewer->unselectAllLeaves();
        }
        if ( selectedLineSegments == NULL ) {
            viewer->unselectAllLineSegments();
        }
        if ( reach.isEmpty() ) {
            viewer->unselectAllSectorReach();
        }
        if ( blockGrid == NULL ) {
            viewer->unselectAllBlockGrid();
        }
        applyDemo();
        applyMap(selectedVertices != NULL || selectedLines != NULL || selectedLineSides != NULL ||
                 selectedSectors != NULL || selectedNodes != NULL || selectedLeaves != NULL ||
                 selectedLineSegments != NULL || !reach.isEmpty() || blockGrid != NULL);
        applyThings();
        if ( selectedVertices != NULL ) {
            viewer->selectVertices(selectedVertices->getLump(), selectedVertices->getVertex());
            delete selectedVertices;
        }
        if ( selectedLines != NULL ) {
            viewer->selectLines(selectedLines->getLump(), selectedLines->getLine());
            delete selectedLines;
        }
        if ( selectedLineSides != NULL ) {
            viewer->selectLineSides(selectedLineSides->getLump(), selectedLineSides->getLineSide());
            delete selectedLineSides;
        }
        if ( selectedSectors != NULL ) {
            viewer->selectSectors(selectedSectors->getLump(), selectedSectors->getSector());
            delete selectedSectors;
        }
        if ( selectedNodes != NULL ) {
            viewer->selectNodes(selectedNodes->getLump(), selectedNodes->getNode());
            delete selectedNodes;
        }
        if ( selectedLeaves != NULL ) {
            viewer->selectLeaves(selectedLeaves->getLump(), selectedLeaves->getLeaf());
            delete selectedLeaves;
        }
        if ( selectedLineSegments != NULL ) {
            viewer->selectLineSegments(selectedLineSegments->getLump(), selectedLineSegments->getLineSegment());
            delete selectedLineSegments;
        }
        if ( !reach.isEmpty() ) {
            if ( hasSectorReachPair && sectorReachPairLump.equals(reach) ) {
                viewer->selectSectorReach(reach, sectorReachPairFrom, sectorReachPairTo);
            }
            else {
                viewer->selectSectorReach(reach, -1, -1);
            }
        }
        if ( blockGrid != NULL ) {
            viewer->selectBlockGrid(blockGrid->getLump(), blockGrid->getBlock(), blockGrid->getList(),
                                    blockGrid->getWord());
            delete blockGrid;
        }
        updateTitle();
        glutPostRedisplay();
    }

    /**
    The palette that the selection names, drawn over the map
    */
    void applyPalette()
    {
        DoomViewerPaletteSelection *selection = NULL;
        String problem;

        hudPalette = NULL;
        if ( requested ) {
            selection = DoomViewerElementPath::paletteOf(requestElementName, requestType);
        }
        if ( selection == NULL ) {
            return;
        }
        if ( !readPalettes(selection->getLump(), &problem) ) {
            reportError(String("The palette could not be read: ") + problem);
        }
        else if ( paletteLump.equals(selection->getLump()) && selection->getPalette() < palettes.size() ) {
            hudPalette = palettes.get(selection->getPalette());
            hudName = selection->getPaletteName();
            hudColor = (int)selection->getColor();
        }
        delete selection;
    }

    /**
    The light map that the selection names, with its palette A
    */
    void applyColorMap()
    {
        DoomViewerColorMapSelection *selection = NULL;
        String problem;

        hudOriginal = NULL;
        hudColorMap = NULL;
        if ( requested ) {
            selection = DoomViewerElementPath::colorMapOf(requestElementName, requestType);
        }
        if ( selection == NULL ) {
            return;
        }
        if ( !readColorMaps(selection->getLump(), &problem) ||
             !readPalettes(colorMapPaletteLump, &problem) ) {
            reportError(String("The light maps could not be read: ") + problem);
        }
        else if ( colorMaps != NULL && colorMapLump.equals(selection->getLump()) &&
                  paletteLump.equals(colorMapPaletteLump) && selection->getMap() < colorMaps->getCount() &&
                  colorMapPaletteIndex >= 0 && colorMapPaletteIndex < palettes.size() ) {
            hudOriginal = palettes.get(colorMapPaletteIndex);
            hudColorMap = &colorMaps->getMap(selection->getMap());
        }
        delete selection;
    }

    /**
    The screen of text that the selection names, and the font to draw it
    */
    void applyTextScreen()
    {
        String lumpName;
        String problem;

        textScreenShown = FALSE;
        if ( requested ) {
            lumpName = DoomViewerElementPath::textScreenOf(requestElementName, requestType);
        }
        if ( lumpName.isEmpty() ) {
            return;
        }
        if ( !readTextScreen(lumpName, &problem) ) {
            reportError(String("The screen of text could not be read: ") + problem);
            return;
        }
        textScreenShown = textScreen != NULL && textScreenLump.equals(lumpName);
        if ( textScreenShown && vgaFont == NULL && !readVgaFont(&problem) ) {
            reportError(String("The VGA font could not be read: ") + problem);
        }
    }

    /**
    The texture that the selection names, or the picture of the HUD, the GUI or
    the font, and the palettes of PLAYPAL to draw it
    */
    void applyTextureLump()
    {
        String lumpName;
        String problem;

        textureLumpShown = FALSE;
        if ( requested && DoomViewerElementPath::textScreenOf(requestElementName, requestType).isEmpty() ) {
            lumpName = DoomViewerElementPath::textureLumpOf(requestElementName);
        }
        if ( lumpName.isEmpty() ) {
            return;
        }
        if ( !readTextureLump(lumpName, &problem) ) {
            reportError(String("The texture could not be read: ") + problem);
            return;
        }
        textureLumpShown = textureLump != NULL && textureLumpName.equals(lumpName);
        if ( textureLumpShown && !readPalettes("PLAYPAL", &problem) ) {
            reportError(String("The palette could not be read: ") + problem);
        }
    }

    /**
    The wall texture of TEXTURE1 or TEXTURE2 that the selection names, and the
    palettes of PLAYPAL to draw it
    */
    void applyTextureComposition()
    {
        DoomViewerTextureSelection *selection = NULL;
        String problem;

        textureCompositionShown = FALSE;
        selectedPatch = -1;
        if ( requested ) {
            selection = DoomViewerElementPath::textureOf(requestElementName);
        }
        if ( selection == NULL ) {
            return;
        }
        textureCompositionShown = readTextureComposition(selection->getLump(), selection->getTexture(), &problem);
        selectedPatch = selection->getPatch();
        delete selection;
        if ( !textureCompositionShown ) {
            reportError(String("The wall texture could not be read: ") + problem);
            return;
        }
        if ( !readPalettes("PLAYPAL", &problem) ) {
            reportError(String("The palette could not be read: ") + problem);
        }
    }

    /// The sound that the selection names, digitized or of the PC speaker, with its bar; none for another selection
    void applySound()
    {
        String lumpName;
        String problem;

        if ( requested ) {
            lumpName = DoomViewerElementPath::soundOf(requestElementName);
        }
        if ( lumpName.isEmpty() ) {
            soundBar.showSound(NULL);
            return;
        }
        if ( !readSoundLump(lumpName, &problem) ) {
            reportError(String("The sound could not be read: ") + problem);
        }
        soundBar.showSound(soundLump != NULL && soundLumpName.equals(lumpName) ? soundLump : NULL);
    }

    /**
    Draws the texture of the selection last, over the scene, in the colors of
    the first palette of PLAYPAL
    */
    void drawTextureLump()
    {
        const double time = glutGet(GLUT_ELAPSED_TIME) / 1000.0;

        textureLumpStep = textureLumpStepAt(time);
        if ( textureLumpShown && paletteLump.equals("PLAYPAL") && palettes.size() > 0 ) {
            textureLumpRenderer.draw(*textureLump, *palettes.get(0), ticOf(time), width, height);
        }
    }

    /**
    Draws the wall texture of the selection with its patches, over the scene,
    in the colors of the first palette of PLAYPAL
    */
    void drawTextureComposition()
    {
        if ( textureCompositionShown && paletteLump.equals("PLAYPAL") && palettes.size() > 0 ) {
            textureCompositionRenderer.draw(*textureComposition, *palettes.get(0), selectedPatch, width, height);
        }
    }

    /**
    The step of the animation of the texture shown at a time, in seconds; -1
    without an animated texture
    */
    long textureLumpStepAt(double time) const
    {
        if ( !textureLumpShown || !textureLump->isAnimated() ) {
            return -1;
        }
        return textureLump->getFrameAt(ticOf(time));
    }

    static long ticOf(double time)
    {
        return (long)(time * DoomPlayerMotion::TICS_PER_SECOND);
    }

    /**
    Plays the demo that the selection names (the lump or its commands), going
    on from where it is when it is the demo shown; a command pauses it after
    the tic of the command. Another element of the lump of the demo shown
    goes on with it, and any other selection stops it
    */
    void applyDemo()
    {
        DoomViewerDemoSelection *selection = NULL;
        const DoomDemo *demo;
        String problem;
        long command;
        BOOLEAN played;

        if ( requested ) {
            selection = DoomViewerElementPath::demoOf(requestElementName, requestType);
        }
        if ( selection == NULL ) {
            String lump;
            if ( requested ) {
                lump = DoomViewerElementPath::lumpOf(requestElementName);
            }
            if ( !lump.isEmpty() && lump.equals(viewer->getDemoName()) ) {
                viewer->resumeDemo();
            }
            else {
                viewer->stopDemo();
            }
            return;
        }
        const String lump(selection->getLump());
        command = selection->getCommand();
        delete selection;
        if ( !readDemo(lump, &demo, &problem) ) {
            viewer->stopDemo();
            reportError(String("The demo could not be played: ") + problem);
            return;
        }
        if ( demo == NULL ) {
            viewer->stopDemo();
            return;
        }
        played = TRUE;
        if ( command >= 0 ) {
            played = viewer->pauseDemoAt(lump, demo, command / demo->getPlayerCount() + 1);
        }
        else if ( lump.equals(viewer->getDemoName()) ) {
            viewer->resumeDemo();
        }
        else {
            played = viewer->playDemo(lump, demo, 0);
        }
        if ( !played ) {
            problem = viewer->getProblem();
            viewer->stopDemo();
            reportError(String("The demo could not be played: ") + problem);
        }
    }

    /**
    Shows the map that the selection is inside of (the lump of a map or any
    element of it), unless a demo plays; any other selection keeps the map
    shown
    @param keepsThePlan whether the selection is seen in the plan view
    */
    void applyMap(BOOLEAN keepsThePlan)
    {
        String lump;

        if ( requested ) {
            lump = DoomViewerElementPath::lumpOf(requestElementName);
        }
        if ( lump.isEmpty() || !viewer->getDemoName().isEmpty() ) {
            return;
        }
        viewer->showMapNamed(lump, keepsThePlan);
        if ( !viewer->getProblem().isEmpty() ) {
            reportError(String("The map could not be read: ") + viewer->getProblem());
        }
    }

    /**
    Shows in the scene the things of a map that the selection names (the
    array of things of the map, or one of them), when it is the map shown;
    any other selection removes them
    */
    void applyThings()
    {
        DoomViewerThingSelection *selection = NULL;

        if ( requested ) {
            selection = DoomViewerElementPath::thingOf(requestElementName, requestType);
        }
        if ( selection == NULL ) {
            viewer->unselectAllThings();
            return;
        }
        viewer->selectThings(selection->getLump(), selection->getThing());
        delete selection;
    }

    /**
    Opens the WAD at the start of a lump. NULL, with the problem, when it can
    not be read, and NULL with the problem empty when it has no such lump
    */
    FilePersistenceElement *openLump(const String &lumpName, long *outSize, String *outProblem)
    {
        FilePersistenceElement *wad;
        long index;

        *outProblem = "";
        wad = FilePersistenceElement::open(wadFile.c_str(), FilePersistenceElement::OPEN_READ);
        if ( wad == NULL ) {
            *outProblem = wadFile + " (No such file or directory)";
            return NULL;
        }
        if ( directory == NULL ) {
            WadDirectory *imported = new WadDirectory();
            if ( WadArchivePersistence::importDirectory(*wad, imported, outProblem) ) {
                directory = imported;
            }
            else {
                delete imported;
                closeWad(wad);
                return NULL;
            }
        }
        index = directory->findLump(lumpName);
        if ( index < 0 ) {
            closeWad(wad);
            return NULL;
        }
        const WadLump &lump = directory->getLump(index);
        if ( wad->seek(lump.getPosition()) != PERSISTENCE_OK ) {
            *outProblem = "can not seek the lump";
            closeWad(wad);
            return NULL;
        }
        *outSize = lump.getSize();
        return wad;
    }

    static void closeWad(FilePersistenceElement *wad)
    {
        wad->close();
        delete wad;
    }

    /**
    Reads the palettes of a lump, unless they are the ones read last; none
    when the WAD has no such lump. FALSE, with the problem, when they can not
    be read.
    */
    BOOLEAN readPalettes(const String &lumpName, String *outProblem)
    {
        FilePersistenceElement *wad;
        ArrayList<RGBColorPalette *> imported;
        long size = 0;
        BOOLEAN read;

        if ( paletteLump.equals(lumpName) ) {
            return TRUE;
        }
        wad = openLump(lumpName, &size, outProblem);
        if ( wad == NULL ) {
            return outProblem->isEmpty();
        }
        read = DoomPalettePersistence::importPalettes(*wad, size, &imported, outProblem);
        if ( read ) {
            hudPalette = NULL;
            hudOriginal = NULL;
            releasePalettes();
            palettes = imported;
            paletteLump = lumpName;
        }
        closeWad(wad);
        return read;
    }

    void releasePalettes()
    {
        long k;

        for ( k = 0; k < palettes.size(); k++ ) {
            delete palettes.get(k);
        }
        palettes.clear();
        paletteLump = "";
    }

    /**
    Reads the light maps of a lump, unless they are the ones read last; none
    when the WAD has no such lump. FALSE, with the problem, when they can not
    be read.
    */
    BOOLEAN readColorMaps(const String &lumpName, String *outProblem)
    {
        FilePersistenceElement *wad;
        DoomColorMaps *imported;
        long size = 0;

        if ( colorMaps != NULL && colorMapLump.equals(lumpName) ) {
            return TRUE;
        }
        wad = openLump(lumpName, &size, outProblem);
        if ( wad == NULL ) {
            return outProblem->isEmpty();
        }
        imported = DoomColorMapPersistence::importColorMaps(*wad, size, outProblem);
        closeWad(wad);
        if ( imported == NULL ) {
            return FALSE;
        }
        hudColorMap = NULL;
        delete colorMaps;
        colorMaps = imported;
        colorMapLump = lumpName;
        return TRUE;
    }

    /**
    Reads the screen of text of a lump, unless it is the one read last; none
    when the WAD has no such lump. FALSE, with the problem, when it can not
    be read.
    */
    BOOLEAN readTextScreen(const String &lumpName, String *outProblem)
    {
        FilePersistenceElement *wad;
        DoomTextScreen *screen;
        VgaTextScreenDump *dump;
        long size = 0;

        if ( textScreen != NULL && textScreenLump.equals(lumpName) ) {
            return TRUE;
        }
        wad = openLump(lumpName, &size, outProblem);
        if ( wad == NULL ) {
            return outProblem->isEmpty();
        }
        screen = DoomTextScreenPersistence::importTextScreen(*wad, size, outProblem);
        closeWad(wad);
        if ( screen == NULL ) {
            return FALSE;
        }
        dump = new VgaTextScreenDump(screen->toBytes());
        delete screen;
        if ( !dump->getProblem().isEmpty() ) {
            *outProblem = dump->getProblem();
            delete dump;
            return FALSE;
        }
        textScreenRenderer.disposeGlResources();
        delete textScreen;
        textScreen = dump;
        textScreenLump = lumpName;
        return TRUE;
    }

    /**
    Reads the sound of a lump, unless it is the one read last; none when the
    WAD has no such lump or DMX does not play it. FALSE, with the problem,
    when it can not be read.
    */
    BOOLEAN readSoundLump(const String &lumpName, String *outProblem)
    {
        FilePersistenceElement *wad;
        long size = 0;

        if ( soundLump != NULL && soundLumpName.equals(lumpName) ) {
            return TRUE;
        }
        wad = openLump(lumpName, &size, outProblem);
        if ( wad == NULL ) {
            return outProblem->isEmpty();
        }
        soundBar.showSound(NULL);
        delete soundLump;
        soundLump = DoomSoundLumpPersistence::importSoundLump(*wad, size, lumpName, outProblem);
        soundLumpName = lumpName;
        closeWad(wad);
        return outProblem->isEmpty();
    }

    /**
    Reads the texture of a lump, unless it is the one read last; none when
    the WAD has no such lump. FALSE, with the problem, when it can not be
    read.
    */
    BOOLEAN readTextureLump(const String &lumpName, String *outProblem)
    {
        FilePersistenceElement *wad;
        DoomTextureLump *imported;
        long size = 0;

        if ( textureLump != NULL && textureLumpName.equals(lumpName) ) {
            return TRUE;
        }
        wad = openLump(lumpName, &size, outProblem);
        if ( wad == NULL ) {
            return outProblem->isEmpty();
        }
        imported = DoomTextureLumpPersistence::importTextureLump(*wad, *directory, directory->findLump(lumpName),
                                                                 outProblem);
        closeWad(wad);
        if ( imported == NULL ) {
            return FALSE;
        }
        textureLumpRenderer.disposeGlResources();
        delete textureLump;
        textureLump = imported;
        textureLumpName = lumpName;
        return TRUE;
    }

    /**
    Reads a wall texture of TEXTURE1 or TEXTURE2, unless it is the one read
    last. FALSE, with the problem, when it can not be read.
    */
    BOOLEAN readTextureComposition(const String &lumpName, long index, String *outProblem)
    {
        FilePersistenceElement *wad;
        DoomTextureComposition *imported;
        long size = 0;

        if ( textureComposition != NULL && textureComposition->getLump().equals(lumpName) &&
             textureComposition->getIndex() == index ) {
            return TRUE;
        }
        wad = openLump(lumpName, &size, outProblem);
        if ( wad == NULL ) {
            return FALSE;
        }
        imported = DoomTextureCompositionPersistence::importComposition(*wad, *directory, lumpName, index, outProblem);
        closeWad(wad);
        if ( imported == NULL ) {
            return FALSE;
        }
        textureCompositionRenderer.disposeGlResources();
        delete textureComposition;
        textureComposition = imported;
        return TRUE;
    }

    /**
    Reads the font of the screens of text
    */
    BOOLEAN readVgaFont(String *outProblem)
    {
        FilePersistenceElement *in = FilePersistenceElement::open(VGA_FONT_FILE, FilePersistenceElement::OPEN_READ);
        long size = 0;

        if ( in == NULL ) {
            *outProblem = String(VGA_FONT_FILE) + " (No such file or directory)";
            return FALSE;
        }
        if ( in->length(&size) != PERSISTENCE_OK ) {
            *outProblem = "can not read its length";
            closeWad(in);
            return FALSE;
        }
        vgaFont = VgaFontPersistence::importFont(*in, size, outProblem);
        closeWad(in);
        return vgaFont != NULL;
    }

    /**
    The demo of a lump, read once; NULL when the WAD has no such lump or it
    is not a demo of Doom. FALSE, with the problem, when it can not be read.
    */
    BOOLEAN readDemo(const String &lumpName, const DoomDemo **outDemo, String *outProblem)
    {
        FilePersistenceElement *wad;
        DoomDemo *demo = NULL;
        long size = 0;
        long k;

        for ( k = 0; k < demoLumps.size(); k++ ) {
            if ( demoLumps.get(k).equals(lumpName) ) {
                *outDemo = demos.get(k);
                return TRUE;
            }
        }
        wad = openLump(lumpName, &size, outProblem);
        if ( wad == NULL && !outProblem->isEmpty() ) {
            return FALSE;
        }
        if ( wad != NULL ) {
            demo = DoomDemoPersistence::importDemo(*wad, size, outProblem);
            closeWad(wad);
            if ( demo == NULL && !outProblem->isEmpty() ) {
                return FALSE;
            }
        }
        demoLumps.add(lumpName);
        demos.add(demo);
        *outDemo = demo;
        return TRUE;
    }
};

static DoomExampleApp *app = NULL;

static void
displayCallback()
{
    app->display();
}

static void
reshapeCallback(int width, int height)
{
    app->reshape(width, height);
}

static void
timerCallback(int /*value*/)
{
    app->frame();
    glutTimerFunc(FRAME_MILLISECONDS, timerCallback, 0);
}

static void
keyboardCallback(unsigned char key, int, int)
{
    app->keyPressed(GlutSystem::glut2vsdkKeyEvent(key, glutGetModifiers()));
}

static void
keyboardUpCallback(unsigned char key, int, int)
{
    app->keyReleased(GlutSystem::glut2vsdkKeyEvent(key, glutGetModifiers()));
}

static void
specialCallback(int key, int, int)
{
    app->keyPressed(GlutSystem::glut2vsdkSpecialKeyEvent(key, glutGetModifiers()));
}

static void
specialUpCallback(int key, int, int)
{
    app->keyReleased(GlutSystem::glut2vsdkSpecialKeyEvent(key, glutGetModifiers()));
}

static void
mouseCallback(int button, int state, int x, int y)
{
    app->mouse(button, state, x, y);
}

static void
motionCallback(int x, int y)
{
    app->motion(x, y, TRUE);
}

static void
passiveMotionCallback(int x, int y)
{
    app->motion(x, y, FALSE);
}

int
main(int argc, char **argv)
{
    DoomExampleOptions options;
    WindowSystemOptions windowOptions(WINDOW_WIDTH, WINDOW_HEIGHT, "DoomExample", FALSE);
    CommandLineParser parser("DoomExample", "[options] [FILE.wad]");
    options.configure(parser);
    parser.addGroup(windowOptions);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if ( CommandLineParser::reportOutcome(parser, result, &exitCode) ) {
        return exitCode;
    }
    options.takeOperands(result);

    GlutSystem::initialize(argv[0], windowOptions);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    GlutSystem::createWindow(windowOptions);

    app = new DoomExampleApp(!windowOptions.isTitleGiven());
    if ( !app->start(options) ) {
        delete app;
        return 1;
    }

    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutKeyboardFunc(keyboardCallback);
    glutKeyboardUpFunc(keyboardUpCallback);
    glutSpecialFunc(specialCallback);
    glutSpecialUpFunc(specialUpCallback);
    glutMouseFunc(mouseCallback);
    glutMotionFunc(motionCallback);
    glutPassiveMotionFunc(passiveMotionCallback);
    glutTimerFunc(FRAME_MILLISECONDS, timerCallback, 0);

    glutMainLoop();
    return 0;
}
