#include <glad/gl.h>
#include "vsdk/toolkit/render/opengl4/OpenGL4Loader.h"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "java/io/IOException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/Math.h"
#include "java/io/File.h"
#include "java/lang/String.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/GlfwLabelImageProvider.h"
#include "vsdk/toolkit/gui/GlfwSystem.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandFilePoller.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerController.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerListener.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerRequestFileWriter.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerBlockGridSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerElementPath.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLeafSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLineSegmentSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLineSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerLineSideSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerNodeSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerSectorSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerTextureSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerThingSelection.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerVertexSelection.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomDemoPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"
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
#include "vsdk/toolkit/media/doom/DoomSoundLump.h"
#include "vsdk/toolkit/media/doom/DoomTextScreen.h"
#include "vsdk/toolkit/media/doom/DoomTextureComposition.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"
#include "vsdk/toolkit/physics/doom/DoomDemo.h"
#include "vsdk/toolkit/physics/doom/DoomPlayerMotion.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4DoomColorMapRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4DoomTextureCompositionRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4DoomTextureLumpRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RGBColorPaletteRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4VgaTextScreenDumpRenderer.h"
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
  at start; `--commands FILE`: a file polled for `GuiViewerCommand` lines;
  `--requests FILE`: a file where the requests of the window to its host are
  appended as `GuiViewerRequest` lines (`GuiViewerRequestFileWriter`).

As a `GuiViewerController`, the window shows the elements its host selects
(the paths of `DoomViewerElementPath`): a palette of PLAYPAL, or one of its
colors, is drawn over the map by `OpenGL4RGBColorPaletteRenderer`, with two
white triangles pointing to the selected color. COLORMAP, or one of its light
maps, is drawn by `OpenGL4DoomColorMapRenderer`: a palette A and the palette
B that the map gives it; A is the palette of `setColorMapPalette`, the first
one of PLAYPAL until the host chooses another. ENDOOM (a lump of type
`DoomTextScreen`) is drawn as the VGA shows it by
`OpenGL4VgaTextScreenDumpRenderer`: the image of its `VgaTextScreenDump` with
the 8 x 16 font of the IBM VGA (`etc/fonts/ibmVga8x16.f16`), scaled by the
largest whole factor that fits in the window and with the nearest pixel. A
texture, a flat of `FlatTextures`, a patch of the walls of `WallTextures`, a
sprite of `Sprites`, a picture of the HUD or the GUI of the game, of `HUD` or
`GUI`, or a character of the font of the messages, of `FONT` (its lump or
anything inside it), is drawn over whatever the window shows by
`OpenGL4DoomTextureLumpRenderer`, in the colors of the first palette of
PLAYPAL: at its own size in the upper right corner, under its name, its kind
and its size in pixels and in bytes, when it takes part in an animation of
the engine its animation under it, playing at 35 tics per second with its
frames (`DoomTextureLumpPersistence`; for a sprite, the frames of its sprite
seen from its angle, placed by their origin), and the same picture enlarged by the
largest whole factor that fits in the rest of the window, at the left. A
wall texture that TEXTURE1 or TEXTURE2 defines, in `Patches` (`texture[k]` or
anything inside it, its `offset[k]`, or the lump for its first one), is drawn
the same way by `OpenGL4DoomTextureCompositionRenderer`: the texture with each
of its patches inside a frame of its color, and the patches taken apart beside
it or under it, with their names, their indexes in PNAMES and their origins; a
`patch[p]` of it has white and wider frames. A
sound of `Sounds` (its lump or anything inside it), digitized or of the PC
speaker, has at the bottom of the window the bar of a media player made in 3D
(`MediaPlayerBar`, drawn by `OpenGL4MediaPlayerBarRenderer`): the button that
plays and pauses, the timeline with its knob and the button that stops, with
the name, the format, the position and the state at its right. The pointer
over the bar is for the bar, and the sound is heard through the sound library
of the platform (`vitral_audio`; in silence when VITRAL was built without
one); any other selection removes the bar and stops the sound. A
demo (a lump of type `DoomDemo`, or its array of commands) is played by
`DoomMapViewer::playDemo`: the map of the demo, at the eyes of the player,
which walks with the commands of the demo, with the demo and its tic in the
title; one of its commands pauses it after the tic of that command
(`DoomMapViewer::pauseDemoAt`), so that going from command to command moves
the player tic by tic, forward or back; the demo, its commands or another
element of the same lump go on from there (`resumeDemo`). A map (its lump,
such as `wad.contents.Levels.E1M3`, or any element inside it) is shown by
`DoomMapViewer::showMapNamed`, unless a demo plays. The things of a map (its
array `things`, of type `DoomMapThing[]`) are shown in its scene, and one of
them (`thing[k]` or one of its fields) alone (`DoomMapViewer::selectThings`):
blocks of the shape and the color of their category, standing on the floor
and facing their angle, in both modes of the camera. The vertices of a map
(its array `vertices`, of type `Vector2Di[]`), or one of them (`vertex[k]` or
one of its fields), are shown from above with an orthogonal camera, as red
points with a white box from the lowest to the highest 3D vertex of each
selected one and its index (`DoomMapViewer::selectVertices`); a click near a
vertex there asks the host to select it (`selectElementRequested`; without a
listener the window selects it), and near a vertex that only the 3D model has
writes a note beside it. The lines of a map (its array `lineDefs`, of type
`DoomLine[]`), or one of them (`lineDef[k]` or one of its fields), do the same
in yellow over the white edges of the 3D model (`DoomMapViewer::selectLines`),
and a click near a line asks the host to select it. The sides of the lines
(the array `sideDefs`, of type `DoomLineSide[]`), or one of them (`sideDef[k]`
or one of its fields), are shown as oriented edges, each one with a mark into
its sector, and one of them among the edges of its sector
(`DoomMapViewer::selectLineSides`), with its wall seen from the front, with
its textures, in the upper right corner; a click asks the host for the side of
the line where the pointer is. The sectors of a map (its array `sectors`, of
type `DoomSector[]`) are shown as the wires of its 3D model from above, and
one of them (`sector[k]` or one of its fields) with its floor, its ceiling and
the walls that face it, with their textures, among those wires, and its
ceiling over its floor in the upper left corner
(`DoomMapViewer::selectSectors`); a click asks the host for the sector of the
surface under the pointer, in the plan view and at the eyes of the player.
One node of the BSP of a map (`node[k]` of its array `nodes`, of type
`DoomBspNode[]`, or one of its fields) is drawn over the wires of the map from
above (`DoomMapViewer::selectNodes`), with the sub sectors of its subtree with
their surfaces: the frames of the boxes of its children, of the colors of
their boxes in the drawing of the tree, with `right:` and `left:` and their
children, its partition line clipped to the box of the vertices of the map,
and the arrow of its direction from the square of its origin; the whole array
frames the map and draws the root of the tree the same way. One leaf of the
BSP, a sub sector (`subSector[k]` of its array `subSectors`, of type
`DoomBspLeaf[]`, or one of its fields), is drawn with its surfaces among the
wires of the map from above (`DoomMapViewer::selectLeaves`): its walls in
yellow, its openings, which the partition lines of the nodes above it make, in
dashed cyan, and its table in the upper left corner; the whole array draws
every leaf over the whole map. A click asks the host for the leaf of the
surface under the pointer, in the plan view and at the eyes of the player.
One line segment of the BSP, a seg (`seg[k]` of its array `segs`, of type
`DoomBspLineSegment[]`, or one of its fields), is drawn inside its leaf, as
the leaves are drawn, as an oriented edge with a mark into the leaf
(`DoomMapViewer::selectLineSegments`), with the wall of the side of its line
in the upper right corner and the span of the line segment framed on it; the
whole array draws every line segment over the whole map. A click asks the
host for the line segment of the side where the pointer is, near a line, in
the plan view, and for the one of the wall under the pointer at the eyes of
the player. Selecting the REJECT matrix of a map (`reject`, of type
`DoomSectorReachRejectionTable`) shows the cell of `setSectorReachPair`, a
pair of sectors, when the host chose one in that map
(`DoomMapViewer::selectSectorReach`): both sectors with their surfaces among
the wires of the map from above, the sight line between their centers in
yellow with their numbers, and in the upper left corner the two sectors and
what the bit of the pair says; with no cell chosen it shows the wires of the
whole map. Selecting the BLOCKMAP of a map (`blockMap`, of type
`DoomLineBlockGrid`, its `header`, `offsets` or `lists`) shows its grid over
the wires of the map from above, with the lines of every list; an `offset[k]`
shows the block k, and a `list[j]` (or one of its words) the blocks that
point to it, with the lines of the list (`DoomMapViewer::selectBlockGrid`).
The arrays of the geometry of a map are in its group `Geometry`
(`wad.contents.Levels.E1M1.Geometry.vertices`) and those of its BSP in its group
`Bsp2D` (`wad.contents.Levels.E1M1.Bsp2D.nodes`).
Any other selection
removes them, and stops the demo. The commands go through `getCommandQueue()`
and are applied once per frame, before the frame is drawn.

The player walks on the map, without a game: no weapon, no doors that open,
no exits; it goes through the lines with a sector behind them (the doors),
and only the one sided walls stop it. Page Down and Page Up change the map,
going round; Shift-2 and Shift-1 go to the next and the previous map, and
stop at the last and the first one. The function keys change the
configuration of the renderer (F8 or T: textures). Tab goes to the free
camera over the map, where a yellow arrow shows where the player is and where
it looks. Escape asks the host to select nothing, through the
`GuiViewerListener` of `setGuiViewerListener` (`--requests`), and the window
goes on: the host answers with its commands; without a listener, Escape ends
it.
*/

static const int WINDOW_WIDTH = 960;
static const int WINDOW_HEIGHT = 600;

/**
The GLFW window, which forwards its events to the viewer and draws over the
map what its host selects (a palette, a light map, a screen of text, a
texture)
*/
class DoomExample : public GuiViewerController {
public:
    /**
    @param inWadFile the WAD file, read again for the palettes, the light
    maps, the screens of text, the textures and the demos
    @param inTitleFollowsViewer whether the title of the window is the one of
    the viewer (the map shown), false when `-title` gives it
    */
    DoomExample(GLFWwindow* inWindow, DoomMapViewer* inViewer, const java::String& inWadFile,
                bool inTitleFollowsViewer)
        : window(inWindow), viewer(inViewer), wadFile(inWadFile), titleFollowsViewer(inTitleFollowsViewer),
          labelImageProvider(), paletteRenderer(&labelImageProvider), colorMapRenderer(&labelImageProvider),
          textScreenRenderer(), textureLumpRenderer(&labelImageProvider),
          textureCompositionRenderer(&labelImageProvider), soundBar(&labelImageProvider),
          commandQueue(), poller(nullptr), listener(nullptr), lastPollMilliseconds(0),
          directory(nullptr), hasRequest(false), requestElement(), requestType(), paletteLumps(),
          hudPalette(nullptr), hudName(), hudColor(-1), colorMapLumps(), colorMapPaletteLump("PLAYPAL"),
          colorMapPalette(0), hasSectorReachPair(false), sectorReachLump(), sectorReachFrom(-1), sectorReachTo(-1),
          hudOriginal(nullptr), hudMap(nullptr), textScreenLumps(), textScreen(nullptr),
          vgaFont(nullptr), vgaFontRead(false), textureLumps(), textureLump(nullptr), textureLumpPalette(nullptr),
          textureLumpStep(-1), textureCompositions(), textureComposition(nullptr), selectedPatch(-1),
          soundLumps(), demoLumps(), title(), width(WINDOW_WIDTH),
          height(WINDOW_HEIGHT), redraw(true), pressed(false), pressedX(0.0), pressedY(0.0)
    {
        glfwSetWindowUserPointer(window, this);
        glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
        glfwSetWindowRefreshCallback(window, refreshCallback);
        glfwSetKeyCallback(window, keyCallback);
        glfwSetMouseButtonCallback(window, mouseButtonCallback);
        glfwSetCursorPosCallback(window, cursorPosCallback);
        glfwSetScrollCallback(window, scrollCallback);
    }

    ~DoomExample()
    {
        delete poller;
        delete directory;
        for ( int k = 0; k < paletteLumps.size(); k++ ) {
            for ( int i = 0; i < paletteLumps.get(k)->palettes.size(); i++ ) {
                delete paletteLumps.get(k)->palettes.get(i);
            }
            delete paletteLumps.get(k);
        }
        for ( int k = 0; k < colorMapLumps.size(); k++ ) {
            delete colorMapLumps.get(k)->maps;
            delete colorMapLumps.get(k);
        }
        for ( int k = 0; k < textScreenLumps.size(); k++ ) {
            delete textScreenLumps.get(k)->dump;
            delete textScreenLumps.get(k);
        }
        for ( int k = 0; k < textureLumps.size(); k++ ) {
            delete textureLumps.get(k)->texture;
            delete textureLumps.get(k);
        }
        for ( int k = 0; k < textureCompositions.size(); k++ ) {
            delete textureCompositions.get(k)->texture;
            delete textureCompositions.get(k);
        }
        soundBar.showSound(nullptr);
        for ( int k = 0; k < soundLumps.size(); k++ ) {
            delete soundLumps.get(k)->sound;
            delete soundLumps.get(k);
        }
        for ( int k = 0; k < demoLumps.size(); k++ ) {
            delete demoLumps.get(k)->demo;
            delete demoLumps.get(k);
        }
        delete vgaFont;
    }

    /// The commands of the host, applied once per frame
    GuiViewerCommandQueue* getCommandQueue()
    {
        return &commandQueue;
    }

    /// Polls a file for commands from now on
    void pollCommands(const java::String& file)
    {
        delete poller;
        poller = new GuiViewerCommandFilePoller(java::File(file));
    }

    virtual void selectElement(const java::String& elementName, const java::String& type) override
    {
        hasRequest = true;
        requestElement = elementName;
        requestType = type;
        applyRequest();
    }

    virtual void unselectAllElements() override
    {
        hasRequest = false;
        applyRequest();
    }

    virtual void setGuiViewerListener(GuiViewerListener* inListener) override
    {
        listener = inListener;
    }

    /**
    Chooses the palette A that the light maps are applied to.
    @param lump the name of a lump of palettes, such as `"PLAYPAL"`
    @param palette the index of the palette in the lump
    */
    void setColorMapPalette(const java::String& lump, int palette)
    {
        colorMapPaletteLump = lump;
        colorMapPalette = palette;
        applyRequest();
    }

    /**
    Chooses the cell of the REJECT matrix of a map that its selection shows: a pair of different sectors.
    @param lump the name of the lump of the map, such as `"E1M1"`
    @param from the sector where the monster is, the row of the cell
    @param to the sector of its target, the column of the cell
    */
    void setSectorReachPair(const java::String& lump, int from, int to)
    {
        hasSectorReachPair = true;
        sectorReachLump = lump;
        sectorReachFrom = from;
        sectorReachTo = to;
        applyRequest();
    }

    void run()
    {
        updateTitle();
        glfwGetFramebufferSize(window, &width, &height);
        viewer->reshape(width, height);
        while ( !glfwWindowShouldClose(window) ) {
            readCommands();
            commandQueue.applyPending(this);
            if ( redraw || viewer->isFrameDue(glfwGetTime()) ||
                 textureLumpStepAt(glfwGetTime()) != textureLumpStep || soundBar.getController()->isAnimated() ) {
                redraw = false;
                drawFrame();
            }
            // In GAME_MODE, and while a demo plays, the player moves with the
            // time: a frame at least each tic of the engine, as an animated
            // texture does, and the bar of a sound that plays
            if ( viewer->isAnimated() || (textureLump != nullptr && textureLump->isAnimated()) ||
                 soundBar.getController()->isAnimated() ) {
                glfwWaitEventsTimeout(1.0 / FRAMES_PER_SECOND);
            }
            else if ( poller != nullptr ) {
                glfwWaitEventsTimeout(COMMAND_POLL_MILLISECONDS / 1000.0);
            }
            else {
                glfwWaitEvents();
            }
        }
        paletteRenderer.disposeGlResources();
        colorMapRenderer.disposeGlResources();
        textScreenRenderer.disposeGlResources();
        textureLumpRenderer.disposeGlResources();
        textureCompositionRenderer.disposeGlResources();
        soundBar.disposeGlResources();
        viewer->dispose();
    }

private:
    /// The frames per second while the camera moves: twice the tics of the engine
    static constexpr double FRAMES_PER_SECOND = 70.0;
    static constexpr int COMMAND_POLL_MILLISECONDS = 100;
    /// How far the pointer goes between its press and its release in a click, in pixels
    static constexpr double CLICK_DISTANCE = 4.0;
    /// The font of the screens of text, in `etc/fonts`
    static constexpr const char* VGA_FONT_FILE = "ibmVga8x16.f16";

    /// The palettes of a lump, read once
    struct PaletteLump {
        java::String lump;
        java::ArrayList<RGBColorPalette*> palettes;
    };

    /// The light maps of a lump, read once
    struct ColorMapLump {
        java::String lump;
        DoomColorMaps* maps;
    };

    /// The screen of text of a lump, read once
    struct TextScreenLump {
        java::String lump;
        VgaTextScreenDump* dump;
    };

    /// The texture of a lump, read once; null when it can not be read
    struct TextureLump {
        java::String lump;
        DoomTextureLump* texture;
    };

    /// A wall texture of TEXTURE1 or TEXTURE2, read once; null when it can not be read
    struct TextureComposition {
        java::String lump;
        int index;
        DoomTextureComposition* texture;
    };

    /// The sound of a lump, read once; null when DMX does not play it
    struct SoundLump {
        java::String lump;
        DoomSoundLump* sound;
    };

    /// The demo of a lump, read once; null when it is not a demo of Doom
    struct DemoLump {
        java::String lump;
        DoomDemo* demo;
    };

    GLFWwindow* window;
    DoomMapViewer* viewer;
    java::String wadFile;
    bool titleFollowsViewer;
    GlfwLabelImageProvider labelImageProvider;
    OpenGL4RGBColorPaletteRenderer paletteRenderer;
    OpenGL4DoomColorMapRenderer colorMapRenderer;
    OpenGL4VgaTextScreenDumpRenderer textScreenRenderer;
    OpenGL4DoomTextureLumpRenderer textureLumpRenderer;
    OpenGL4DoomTextureCompositionRenderer textureCompositionRenderer;
    DoomSoundBar soundBar;
    GuiViewerCommandQueue commandQueue;
    GuiViewerCommandFilePoller* poller;
    /// Where the requests of the user go, not owned, or null
    GuiViewerListener* listener;
    long long lastPollMilliseconds;
    WadDirectory* directory;
    /// The last selection the host sent, if any
    bool hasRequest;
    java::String requestElement;
    java::String requestType;
    java::ArrayList<PaletteLump*> paletteLumps;
    const RGBColorPalette* hudPalette;
    java::String hudName;
    int hudColor;
    java::ArrayList<ColorMapLump*> colorMapLumps;
    /// The palette A of the light maps: a palette of a lump of palettes
    java::String colorMapPaletteLump;
    int colorMapPalette;
    /// The cell of the REJECT matrix chosen by the host, when hasSectorReachPair: a map and a pair of sectors
    bool hasSectorReachPair;
    java::String sectorReachLump;
    int sectorReachFrom;
    int sectorReachTo;
    const RGBColorPalette* hudOriginal;
    const DoomColorMap* hudMap;
    java::ArrayList<TextScreenLump*> textScreenLumps;
    const VgaTextScreenDump* textScreen;
    VgaFont* vgaFont;
    bool vgaFontRead;
    java::ArrayList<TextureLump*> textureLumps;
    const DoomTextureLump* textureLump;
    /// The colors of textureLump and textureComposition: the first palette of PLAYPAL, or null
    const RGBColorPalette* textureLumpPalette;
    /// The step of the animation of the texture drawn last, to draw again when it changes
    int textureLumpStep;
    java::ArrayList<TextureComposition*> textureCompositions;
    const DoomTextureComposition* textureComposition;
    int selectedPatch;
    java::ArrayList<SoundLump*> soundLumps;
    java::ArrayList<DemoLump*> demoLumps;
    java::String title;
    int width;
    int height;
    /// Whether something changed since the last frame, besides what the time changes
    bool redraw;
    /// Whether the main button was pressed and the pointer is still near there
    bool pressed;
    double pressedX;
    double pressedY;

    /// Draws the map as it is at this time, and over it what the host selected
    void drawFrame()
    {
        if ( viewer->isAnimated() ) {
            viewer->tick(glfwGetTime());
        }
        viewer->display();
        if ( !viewer->getDemoName().isEmpty() ) {
            updateTitle();
        }
        if ( hudPalette != nullptr ) {
            paletteRenderer.draw(hudPalette, hudName, hudColor, 0, 0, width, height);
        }
        if ( hudOriginal != nullptr && hudMap != nullptr ) {
            colorMapRenderer.draw(hudOriginal, *hudMap, 0, 0, width, height);
        }
        if ( textScreen != nullptr && vgaFont != nullptr ) {
            textScreenRenderer.draw(textScreen, vgaFont, 0, 0, width, height);
        }
        const double now = glfwGetTime();
        textureLumpStep = textureLumpStepAt(now);
        if ( textureLump != nullptr && textureLumpPalette != nullptr ) {
            textureLumpRenderer.draw(*textureLump, *textureLumpPalette, ticOf(now), width, height);
        }
        if ( textureComposition != nullptr && textureLumpPalette != nullptr ) {
            textureCompositionRenderer.draw(*textureComposition, *textureLumpPalette, selectedPatch, width, height);
        }
        soundBar.draw(width, height);
        glfwSwapBuffers(window);
    }

    void readCommands()
    {
        if ( poller == nullptr ) {
            return;
        }
        long long now = java::System::currentTimeMillis();
        if ( now - lastPollMilliseconds < COMMAND_POLL_MILLISECONDS ) {
            return;
        }
        lastPollMilliseconds = now;
        try {
            poller->poll(&commandQueue);
        }
        catch ( const java::IOException& e ) {
            Logger::reportMessage("DoomExample", Logger::WARNING, "DoomExample",
                java::String("Cannot read the commands: ") + e.getMessage());
        }
    }

    /// Shows what the last selection names
    void applyRequest()
    {
        redraw = true;
        applyPalette();
        applyColorMap();
        textScreen = hasRequest ? textScreenOf(requestElement, requestType) : nullptr;
        if ( textScreen != nullptr ) {
            readVgaFont();
        }
        textureLump = hasRequest && DoomViewerElementPath::textScreenOf(requestElement, requestType).isEmpty() ?
            textureLumpOf(requestElement) : nullptr;
        applyTextureComposition();
        soundBar.showSound(hasRequest ? soundLumpOf(requestElement) : nullptr);
        DoomViewerVertexSelection* selectedVertices = hasRequest ?
            DoomViewerElementPath::vertexOf(requestElement, requestType) : nullptr;
        if ( selectedVertices == nullptr ) {
            viewer->unselectAllVertices();
        }
        DoomViewerLineSelection* selectedLines = hasRequest ?
            DoomViewerElementPath::lineOf(requestElement, requestType) : nullptr;
        DoomViewerLineSideSelection* selectedSides = hasRequest ?
            DoomViewerElementPath::lineSideOf(requestElement, requestType) : nullptr;
        // Going from the lines to their sides or back stays in the plan view, with the configuration of the other one
        if ( selectedLines == nullptr && selectedSides == nullptr ) {
            viewer->unselectAllLines();
            viewer->unselectAllLineSides();
        }
        DoomViewerSectorSelection* selectedSectors = hasRequest ?
            DoomViewerElementPath::sectorOf(requestElement, requestType) : nullptr;
        if ( selectedSectors == nullptr ) {
            viewer->unselectAllSectors();
        }
        DoomViewerNodeSelection* selectedNodes = hasRequest ?
            DoomViewerElementPath::nodeOf(requestElement, requestType) : nullptr;
        if ( selectedNodes == nullptr ) {
            viewer->unselectAllNodes();
        }
        DoomViewerLeafSelection* selectedLeaves = hasRequest ?
            DoomViewerElementPath::leafOf(requestElement, requestType) : nullptr;
        if ( selectedLeaves == nullptr ) {
            viewer->unselectAllLeaves();
        }
        DoomViewerLineSegmentSelection* selectedLineSegments = hasRequest ?
            DoomViewerElementPath::lineSegmentOf(requestElement, requestType) : nullptr;
        if ( selectedLineSegments == nullptr ) {
            viewer->unselectAllLineSegments();
        }
        const java::String reach = hasRequest ?
            DoomViewerElementPath::sectorReachRejectionOf(requestElement, requestType) : java::String();
        if ( reach.isEmpty() ) {
            viewer->unselectAllSectorReach();
        }
        DoomViewerBlockGridSelection* blockGrid = hasRequest ?
            DoomViewerElementPath::blockGridOf(requestElement, requestType) : nullptr;
        if ( blockGrid == nullptr ) {
            viewer->unselectAllBlockGrid();
        }
        applyDemo();
        applyMap(selectedVertices != nullptr || selectedLines != nullptr || selectedSides != nullptr ||
                 selectedSectors != nullptr || selectedNodes != nullptr || selectedLeaves != nullptr ||
                 selectedLineSegments != nullptr || !reach.isEmpty() || blockGrid != nullptr);
        applyThings();
        if ( selectedVertices != nullptr ) {
            viewer->selectVertices(selectedVertices->getLump(), selectedVertices->getVertex());
            delete selectedVertices;
        }
        if ( selectedLines != nullptr ) {
            viewer->selectLines(selectedLines->getLump(), selectedLines->getLine());
            delete selectedLines;
        }
        if ( selectedSides != nullptr ) {
            viewer->selectLineSides(selectedSides->getLump(), selectedSides->getLineSide());
            delete selectedSides;
        }
        if ( selectedSectors != nullptr ) {
            viewer->selectSectors(selectedSectors->getLump(), selectedSectors->getSector());
            delete selectedSectors;
        }
        if ( selectedNodes != nullptr ) {
            viewer->selectNodes(selectedNodes->getLump(), selectedNodes->getNode());
            delete selectedNodes;
        }
        if ( selectedLeaves != nullptr ) {
            viewer->selectLeaves(selectedLeaves->getLump(), selectedLeaves->getLeaf());
            delete selectedLeaves;
        }
        if ( selectedLineSegments != nullptr ) {
            viewer->selectLineSegments(selectedLineSegments->getLump(), selectedLineSegments->getLineSegment());
            delete selectedLineSegments;
        }
        if ( !reach.isEmpty() ) {
            if ( hasSectorReachPair && sectorReachLump.equals(reach) ) {
                viewer->selectSectorReach(reach, sectorReachFrom, sectorReachTo);
            }
            else {
                viewer->selectSectorReach(reach, -1, -1);
            }
        }
        if ( blockGrid != nullptr ) {
            viewer->selectBlockGrid(blockGrid->getLump(), blockGrid->getBlock(), blockGrid->getList(),
                blockGrid->getWord());
            delete blockGrid;
        }
        updateTitle();
    }

    /// The palette that the last selection names, if any
    void applyPalette()
    {
        hudPalette = nullptr;
        DoomViewerPaletteSelection* selection = hasRequest ?
            DoomViewerElementPath::paletteOf(requestElement, requestType) : nullptr;
        if ( selection == nullptr ) {
            return;
        }
        try {
            const java::ArrayList<RGBColorPalette*>* palettes = palettesOf(selection->getLump());
            if ( palettes != nullptr && selection->getPalette() < palettes->size() ) {
                hudPalette = palettes->get(selection->getPalette());
                hudName = selection->getPaletteName();
                hudColor = selection->getColor();
            }
        }
        catch ( const java::IOException& e ) {
            reportProblem("The palette could not be read", e);
        }
        delete selection;
    }

    /// The light map that the last selection names, with its palette A, if any
    void applyColorMap()
    {
        hudOriginal = nullptr;
        hudMap = nullptr;
        DoomViewerColorMapSelection* selection = hasRequest ?
            DoomViewerElementPath::colorMapOf(requestElement, requestType) : nullptr;
        if ( selection == nullptr ) {
            return;
        }
        try {
            const DoomColorMaps* maps = colorMapsOf(selection->getLump());
            const java::ArrayList<RGBColorPalette*>* palettes = palettesOf(colorMapPaletteLump);
            if ( maps != nullptr && palettes != nullptr && selection->getMap() < maps->getCount() &&
                 colorMapPalette >= 0 && colorMapPalette < palettes->size() ) {
                hudOriginal = palettes->get(colorMapPalette);
                hudMap = &maps->getMap(selection->getMap());
            }
        }
        catch ( const java::IOException& e ) {
            reportProblem("The light maps could not be read", e);
        }
        delete selection;
    }

    /**
    Plays the demo that the last selection names (the lump or its commands),
    going on from where it is when it is the demo shown; a command pauses it
    after the tic of the command. Another element of the lump of the demo
    shown goes on with it, and any other selection stops it
    */
    void applyDemo()
    {
        DoomViewerDemoSelection* selection = hasRequest ?
            DoomViewerElementPath::demoOf(requestElement, requestType) : nullptr;
        if ( selection == nullptr ) {
            const java::String lump = hasRequest ? DoomViewerElementPath::lumpOf(requestElement) : java::String();
            if ( !lump.isEmpty() && lump.equals(viewer->getDemoName()) ) {
                viewer->resumeDemo();
            }
            else {
                viewer->stopDemo();
            }
            return;
        }
        const java::String lump = selection->getLump();
        try {
            const DoomDemo* demo = demoOf(lump);
            if ( demo == nullptr ) {
                viewer->stopDemo();
            }
            else {
                const int command = selection->getCommand();
                if ( command >= 0 ) {
                    viewer->pauseDemoAt(lump, *demo, command / demo->getPlayerCount() + 1);
                }
                else if ( lump.equals(viewer->getDemoName()) ) {
                    viewer->resumeDemo();
                }
                else {
                    viewer->playDemo(lump, *demo, 0);
                }
            }
        }
        catch ( const java::IOException& e ) {
            viewer->stopDemo();
            reportProblem("The demo could not be played", e);
        }
        delete selection;
    }

    /**
    Shows the map that the last selection is inside of (the lump of a map or
    any element of it), unless a demo plays; any other selection keeps the
    map shown
    @param keepsThePlan whether the selection is seen in the plan view
    */
    void applyMap(bool keepsThePlan)
    {
        const java::String lump = hasRequest ? DoomViewerElementPath::lumpOf(requestElement) : java::String();
        if ( lump.isEmpty() || !viewer->getDemoName().isEmpty() ) {
            return;
        }
        try {
            viewer->showMapNamed(lump, keepsThePlan);
        }
        catch ( const java::IOException& e ) {
            reportProblem("The map could not be read", e);
        }
    }

    /**
    Shows in the scene the things of a map that the selection names (the
    array of things of the map, or one of them), when it is the map shown;
    any other selection removes them
    */
    void applyThings()
    {
        DoomViewerThingSelection* selection = hasRequest ?
            DoomViewerElementPath::thingOf(requestElement, requestType) : nullptr;
        if ( selection == nullptr ) {
            viewer->unselectAllThings();
            return;
        }
        viewer->selectThings(selection->getLump(), selection->getThing());
        delete selection;
    }

    /**
    The WAD at the start of a lump, to be closed and deleted with `closeWad`,
    or null when the WAD has no such lump
    @param size receives the size of the lump
    */
    FilePersistenceElement* openLump(const java::String& lumpName, int* size)
    {
        FilePersistenceElement* wad = FilePersistenceElement::open(wadFile.c_str(),
            FilePersistenceElement::OPEN_READ);
        if ( wad == nullptr ) {
            throw java::IOException(wadFile + " (No such file or directory)");
        }
        try {
            if ( directory == nullptr ) {
                directory = new WadDirectory(WadArchivePersistence::importDirectory(*wad));
            }
            const int index = directory->findLump(lumpName);
            if ( index < 0 ) {
                closeWad(wad);
                return nullptr;
            }
            const WadLump& lump = directory->getLump(index);
            if ( wad->seek(lump.getPosition()) != PERSISTENCE_OK ) {
                throw java::IOException(wadFile + ": can not seek the lump " + lumpName);
            }
            *size = lump.getSize();
        }
        catch ( ... ) {
            closeWad(wad);
            throw;
        }
        return wad;
    }

    static void closeWad(FilePersistenceElement* wad)
    {
        wad->close();
        delete wad;
    }

    /// The palettes of a lump, read once; null when the WAD has no such lump
    const java::ArrayList<RGBColorPalette*>* palettesOf(const java::String& lumpName)
    {
        for ( int k = 0; k < paletteLumps.size(); k++ ) {
            if ( paletteLumps.get(k)->lump.equals(lumpName) ) {
                return &paletteLumps.get(k)->palettes;
            }
        }
        int size = 0;
        FilePersistenceElement* wad = openLump(lumpName, &size);
        if ( wad == nullptr ) {
            return nullptr;
        }
        PaletteLump* read = new PaletteLump();
        read->lump = lumpName;
        try {
            read->palettes = DoomPalettePersistence::importPalettes(*wad, size);
        }
        catch ( ... ) {
            delete read;
            closeWad(wad);
            throw;
        }
        closeWad(wad);
        paletteLumps.add(read);
        return &read->palettes;
    }

    /// The light maps of a lump, read once; null when the WAD has no such lump
    const DoomColorMaps* colorMapsOf(const java::String& lumpName)
    {
        for ( int k = 0; k < colorMapLumps.size(); k++ ) {
            if ( colorMapLumps.get(k)->lump.equals(lumpName) ) {
                return colorMapLumps.get(k)->maps;
            }
        }
        int size = 0;
        FilePersistenceElement* wad = openLump(lumpName, &size);
        if ( wad == nullptr ) {
            return nullptr;
        }
        DoomColorMaps* maps = nullptr;
        try {
            maps = DoomColorMapPersistence::importColorMaps(*wad, size);
        }
        catch ( ... ) {
            closeWad(wad);
            throw;
        }
        closeWad(wad);
        ColorMapLump* read = new ColorMapLump();
        read->lump = lumpName;
        read->maps = maps;
        colorMapLumps.add(read);
        return maps;
    }

    /// The screen of text that a selection names; null for none
    const VgaTextScreenDump* textScreenOf(const java::String& elementName, const java::String& type)
    {
        const java::String lumpName = DoomViewerElementPath::textScreenOf(elementName, type);
        if ( lumpName.isEmpty() ) {
            return nullptr;
        }
        for ( int k = 0; k < textScreenLumps.size(); k++ ) {
            if ( textScreenLumps.get(k)->lump.equals(lumpName) ) {
                return textScreenLumps.get(k)->dump;
            }
        }
        try {
            int size = 0;
            FilePersistenceElement* wad = openLump(lumpName, &size);
            if ( wad == nullptr ) {
                return nullptr;
            }
            DoomTextScreen* screen = nullptr;
            try {
                screen = DoomTextScreenPersistence::importTextScreen(*wad, size);
            }
            catch ( ... ) {
                closeWad(wad);
                throw;
            }
            closeWad(wad);
            TextScreenLump* read = new TextScreenLump();
            read->lump = lumpName;
            read->dump = new VgaTextScreenDump(screen->toBytes());
            delete screen;
            textScreenLumps.add(read);
            return read->dump;
        }
        catch ( const java::IOException& e ) {
            reportProblem("The screen of text could not be read", e);
            return nullptr;
        }
    }

    /// The texture that a selection names, or the picture of the HUD, the GUI or the font; null for none
    const DoomTextureLump* textureLumpOf(const java::String& elementName)
    {
        const java::String lumpName = DoomViewerElementPath::textureLumpOf(elementName);
        if ( lumpName.isEmpty() ) {
            return nullptr;
        }
        for ( int k = 0; k < textureLumps.size(); k++ ) {
            if ( textureLumps.get(k)->lump.equals(lumpName) ) {
                return textureLumps.get(k)->texture;
            }
        }
        DoomTextureLump* texture = nullptr;
        try {
            int size = 0;
            FilePersistenceElement* wad = openLump(lumpName, &size);
            if ( wad != nullptr ) {
                try {
                    texture = DoomTextureLumpPersistence::importTextureLump(*wad, *directory,
                        directory->findLump(lumpName));
                }
                catch ( ... ) {
                    closeWad(wad);
                    throw;
                }
                closeWad(wad);
            }
            readTexturePalette();
        }
        catch ( const java::IOException& e ) {
            reportProblem("The texture could not be read", e);
        }
        TextureLump* read = new TextureLump();
        read->lump = lumpName;
        read->texture = texture;
        textureLumps.add(read);
        return texture;
    }

    /// Reads the colors of the textures, the first palette of PLAYPAL
    void readTexturePalette()
    {
        const java::ArrayList<RGBColorPalette*>* palettes = palettesOf("PLAYPAL");
        textureLumpPalette = palettes != nullptr && palettes->size() > 0 ? palettes->get(0) : nullptr;
    }

    /// The wall texture of TEXTURE1 or TEXTURE2 that the selection names, and the palette to draw it
    void applyTextureComposition()
    {
        DoomViewerTextureSelection* selection = hasRequest ?
            DoomViewerElementPath::textureOf(requestElement) : nullptr;
        textureComposition = nullptr;
        selectedPatch = -1;
        if ( selection == nullptr ) {
            return;
        }
        textureComposition = textureCompositionOf(selection->getLump(), selection->getTexture());
        selectedPatch = selection->getPatch();
        delete selection;
    }

    /// A wall texture of TEXTURE1 or TEXTURE2; null when it can not be read
    const DoomTextureComposition* textureCompositionOf(const java::String& lumpName, int index)
    {
        for ( int k = 0; k < textureCompositions.size(); k++ ) {
            const TextureComposition* known = textureCompositions.get(k);
            if ( known->lump.equals(lumpName) && known->index == index ) {
                return known->texture;
            }
        }
        DoomTextureComposition* texture = nullptr;
        try {
            int size = 0;
            FilePersistenceElement* wad = openLump(lumpName, &size);
            if ( wad != nullptr ) {
                try {
                    texture = DoomTextureCompositionPersistence::importComposition(*wad, *directory, lumpName, index);
                }
                catch ( ... ) {
                    closeWad(wad);
                    throw;
                }
                closeWad(wad);
            }
            readTexturePalette();
        }
        catch ( const java::IOException& e ) {
            reportProblem("The wall texture could not be read", e);
        }
        TextureComposition* read = new TextureComposition();
        read->lump = lumpName;
        read->index = index;
        read->texture = texture;
        textureCompositions.add(read);
        return texture;
    }

    /// The sound that a selection names, digitized or of the PC speaker; null for none
    const DoomSoundLump* soundLumpOf(const java::String& elementName)
    {
        const java::String lumpName = DoomViewerElementPath::soundOf(elementName);
        if ( lumpName.isEmpty() ) {
            return nullptr;
        }
        for ( int k = 0; k < soundLumps.size(); k++ ) {
            if ( soundLumps.get(k)->lump.equals(lumpName) ) {
                return soundLumps.get(k)->sound;
            }
        }
        DoomSoundLump* sound = nullptr;
        try {
            int size = 0;
            FilePersistenceElement* wad = openLump(lumpName, &size);
            if ( wad != nullptr ) {
                try {
                    sound = DoomSoundLumpPersistence::importSoundLump(*wad, size, lumpName);
                }
                catch ( ... ) {
                    closeWad(wad);
                    throw;
                }
                closeWad(wad);
            }
        }
        catch ( const java::IOException& e ) {
            reportProblem("The sound could not be read", e);
        }
        SoundLump* read = new SoundLump();
        read->lump = lumpName;
        read->sound = sound;
        soundLumps.add(read);
        return sound;
    }

    /// The step of the animation of the texture shown at a time, in seconds; -1 without an animated texture
    int textureLumpStepAt(double currentTime) const
    {
        if ( textureLump == nullptr || !textureLump->isAnimated() ) {
            return -1;
        }
        return textureLump->getFrameAt(ticOf(currentTime));
    }

    static long long ticOf(double currentTime)
    {
        return static_cast<long long>(java::Math::floor(currentTime * DoomPlayerMotion::TICS_PER_SECOND));
    }

    /// The demo of a lump, read once; null when the WAD has no such lump or it is not a demo of Doom
    const DoomDemo* demoOf(const java::String& lumpName)
    {
        for ( int k = 0; k < demoLumps.size(); k++ ) {
            if ( demoLumps.get(k)->lump.equals(lumpName) ) {
                return demoLumps.get(k)->demo;
            }
        }
        int size = 0;
        FilePersistenceElement* wad = openLump(lumpName, &size);
        DoomDemo* demo = nullptr;
        if ( wad != nullptr ) {
            try {
                demo = DoomDemoPersistence::importDemo(*wad, size);
            }
            catch ( ... ) {
                closeWad(wad);
                throw;
            }
            closeWad(wad);
        }
        DemoLump* read = new DemoLump();
        read->lump = lumpName;
        read->demo = demo;
        demoLumps.add(read);
        return demo;
    }

    /**
    Reads the font of the screens of text once, from `etc/fonts`, looked for
    from the usual working directories of the examples
    */
    void readVgaFont()
    {
        if ( vgaFontRead ) {
            return;
        }
        vgaFontRead = true;
        const char* folders[] = {
            "../../../../etc/fonts/",
            "../../../etc/fonts/",
            "../../etc/fonts/",
            "../etc/fonts/",
            "etc/fonts/"
        };
        for ( size_t i = 0; i < sizeof(folders) / sizeof(folders[0]); i++ ) {
            const java::String path = java::String(folders[i]) + VGA_FONT_FILE;
            FilePersistenceElement* in = FilePersistenceElement::open(path.c_str(),
                FilePersistenceElement::OPEN_READ);
            if ( in == nullptr ) {
                continue;
            }
            long length = 0;
            try {
                if ( in->length(&length) != PERSISTENCE_OK ) {
                    throw java::IOException(path + ": can not tell its length");
                }
                vgaFont = VgaFontPersistence::importFont(*in, static_cast<int>(length));
            }
            catch ( const java::IOException& e ) {
                reportProblem("The VGA font could not be read", e);
            }
            closeWad(in);
            return;
        }
        Logger::reportMessage("DoomExample", Logger::ERROR, "DoomExample",
            java::String("The VGA font was not found in etc/fonts/") + VGA_FONT_FILE);
    }

    static void reportProblem(const char* problem, const java::IOException& e)
    {
        Logger::reportMessage("DoomExample", Logger::ERROR, "DoomExample",
            java::String(problem) + ": " + e.getMessage());
    }

    void updateTitle()
    {
        if ( !titleFollowsViewer ) {
            return;
        }
        const java::String next = viewer->getTitle();
        if ( !next.equals(title) ) {
            title = next;
            glfwSetWindowTitle(window, title.c_str());
        }
    }

    void forgetThePressAwayFrom(double x, double y)
    {
        const double dx = x - pressedX;
        const double dy = y - pressedY;
        if ( dx * dx + dy * dy > CLICK_DISTANCE * CLICK_DISTANCE ) {
            pressed = false;
        }
    }

    /// An event of the window, in pixels of the frame buffer, where the bar of a sound is
    MouseEvent onSurface(const MouseEvent& event, double windowX, double windowY)
    {
        int windowWidth = 1;
        int windowHeight = 1;
        glfwGetWindowSize(window, &windowWidth, &windowHeight);
        MouseEvent scaled = event;
        scaled.setX(static_cast<int>(windowX * width / java::Math::max(1, windowWidth)));
        scaled.setY(static_cast<int>(windowY * height / java::Math::max(1, windowHeight)));
        return scaled;
    }

    /**
    Asks the host to select the vertex, the line, the side of a line or the
    line segment of the BSP near the pointer, or the sector or the leaf of the
    BSP under it; without a host, selects it
    */
    void pickElement(double windowX, double windowY)
    {
        int windowWidth = 1;
        int windowHeight = 1;
        glfwGetWindowSize(window, &windowWidth, &windowHeight);
        const double x = windowX * width / java::Math::max(1, windowWidth);
        const double y = windowY * height / java::Math::max(1, windowHeight);
        const int vertex = viewer->pickVertexAt(x, y);
        const int line = viewer->pickLineAt(x, y);
        const int lineSide = viewer->pickLineSideAt(x, y);
        const int sector = viewer->pickSectorAt(x, y);
        const int leaf = viewer->pickLeafAt(x, y);
        const int lineSegment = viewer->pickLineSegmentAt(x, y);
        if ( vertex >= 0 ) {
            requestElementSelection(DoomViewerElementPath::pathOfVertex(viewer->getMapName(), vertex),
                DoomViewerElementPath::VERTEX_TYPE);
        }
        else if ( line >= 0 ) {
            requestElementSelection(DoomViewerElementPath::pathOfLine(viewer->getMapName(), line),
                DoomViewerElementPath::LINE_TYPE);
        }
        else if ( lineSide >= 0 ) {
            requestElementSelection(DoomViewerElementPath::pathOfLineSide(viewer->getMapName(), lineSide),
                DoomViewerElementPath::LINE_SIDE_TYPE);
        }
        else if ( sector >= 0 ) {
            requestElementSelection(DoomViewerElementPath::pathOfSector(viewer->getMapName(), sector),
                DoomViewerElementPath::SECTOR_TYPE);
        }
        else if ( leaf >= 0 ) {
            requestElementSelection(DoomViewerElementPath::pathOfLeaf(viewer->getMapName(), leaf),
                DoomViewerElementPath::LEAF_TYPE);
        }
        else if ( lineSegment >= 0 ) {
            requestElementSelection(DoomViewerElementPath::pathOfLineSegment(viewer->getMapName(), lineSegment),
                DoomViewerElementPath::LINE_SEGMENT_TYPE);
        }
    }

    void requestElementSelection(const java::String& path, const java::String& type)
    {
        if ( listener == nullptr ) {
            selectElement(path, type);
        }
        else {
            listener->selectElementRequested(path, type);
        }
    }

    static DoomExample* of(GLFWwindow* win)
    {
        return static_cast<DoomExample*>(glfwGetWindowUserPointer(win));
    }

    /// The application of a window that got an event, whose next frame may be another one
    static DoomExample* changed(GLFWwindow* win)
    {
        DoomExample* app = of(win);
        app->redraw = true;
        return app;
    }

    static void refreshCallback(GLFWwindow* win)
    {
        changed(win);
    }

    static void framebufferSizeCallback(GLFWwindow* win, int newWidth, int newHeight)
    {
        DoomExample* app = changed(win);
        app->width = newWidth;
        app->height = newHeight;
        app->viewer->reshape(newWidth, newHeight);
    }

    static void keyCallback(GLFWwindow* win, int key, int, int action, int mods)
    {
        DoomExample* app = changed(win);
        const KeyEvent event = GlfwSystem::glfw2vsdkKeyEvent(key, mods);
        if ( action == GLFW_PRESS || action == GLFW_REPEAT ) {
            if ( event.getKeycode() == KeyEvent::KEY_ESC ) {
                if ( app->listener != nullptr ) {
                    app->listener->unselectAllElementsRequested();
                }
                else {
                    glfwSetWindowShouldClose(win, GLFW_TRUE);
                }
                return;
            }
            try {
                app->viewer->keyPressed(event);
            }
            catch ( const java::IOException& e ) {
                Logger::reportMessage("DoomExample", Logger::ERROR, "DoomExample",
                    java::String("Input/Output error: ") + e.getMessage());
            }
            app->updateTitle();
        }
        else if ( action == GLFW_RELEASE ) {
            app->viewer->keyReleased(event);
        }
    }

    static void mouseButtonCallback(GLFWwindow* win, int button, int action, int)
    {
        DoomExample* app = changed(win);
        double x = 0.0;
        double y = 0.0;
        glfwGetCursorPos(win, &x, &y);
        MouseEvent event = GlfwSystem::glfw2vsdkMouseEvent(button, action, x, y);
        const MouseEvent onSurface = app->onSurface(event, x, y);
        if ( action == GLFW_PRESS ? app->soundBar.getController()->processMousePressedEvent(onSurface) :
             app->soundBar.getController()->processMouseReleasedEvent(onSurface) ) {
            app->pressed = false;
            return;
        }
        if ( action == GLFW_PRESS ) {
            app->pressed = button == GLFW_MOUSE_BUTTON_LEFT;
            app->pressedX = x;
            app->pressedY = y;
            app->viewer->mousePressed(event);
        }
        else if ( action == GLFW_RELEASE ) {
            app->viewer->mouseReleased(event);
            app->viewer->mouseClicked(event);
            app->forgetThePressAwayFrom(x, y);
            if ( app->pressed && button == GLFW_MOUSE_BUTTON_LEFT ) {
                app->pickElement(x, y);
            }
            app->pressed = false;
        }
    }

    static void cursorPosCallback(GLFWwindow* win, double x, double y)
    {
        DoomExample* app = changed(win);
        MouseEvent event = GlfwSystem::glfw2vsdkMotionEvent(x, y);
        app->forgetThePressAwayFrom(x, y);
        int modifiers = 0;
        if ( glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS ) {
            modifiers |= MouseEvent::BUTTON1_DOWN_MASK;
        }
        if ( glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS ) {
            modifiers |= MouseEvent::BUTTON2_DOWN_MASK;
        }
        if ( glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS ) {
            modifiers |= MouseEvent::BUTTON3_DOWN_MASK;
        }
        event.setModifiers(modifiers);
        const MouseEvent onSurface = app->onSurface(event, x, y);
        if ( modifiers != 0 ? app->soundBar.getController()->processMouseDraggedEvent(onSurface) :
             app->soundBar.getController()->processMouseMovedEvent(onSurface) ) {
            return;
        }
        if ( modifiers != 0 ) {
            app->viewer->mouseDragged(event);
        }
        else {
            app->viewer->mouseMoved(event);
        }
    }

    static void scrollCallback(GLFWwindow* win, double xoffset, double yoffset)
    {
        changed(win)->viewer->mouseWheelMoved(GlfwSystem::glfw2vsdkWheelEvent(xoffset, yoffset));
    }

    DoomExample(const DoomExample& other);
    DoomExample& operator=(const DoomExample& other);
};

static void reportError(const java::String& message)
{
    Logger::reportMessage("DoomExample", Logger::ERROR, "DoomExample", message);
}

int main(int argc, char** argv)
{
    DoomExampleOptions options;
    WindowSystemOptions windowOptions(WINDOW_WIDTH, WINDOW_HEIGHT, "DoomExample", false);
    CommandLineParser parser("DoomExample", "[options] [FILE.wad]");
    options.configure(parser);
    parser.addGroup(windowOptions);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if ( CommandLineParser::reportOutcome(parser, result, &exitCode) ) {
        return exitCode;
    }
    options.takeOperands(result);

    GlfwSystem::prepareInitialization(windowOptions);
    if ( !glfwInit() ) {
        reportError("Failed to initialize GLFW");
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    GLFWwindow* window = GlfwSystem::createWindow(windowOptions);
    if ( window == nullptr ) {
        reportError("Failed to create GLFW window");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    int status = 0;
    if ( !OpenGL4Loader::load(glfwGetProcAddress) ) {
        reportError("Failed to load OpenGL 4");
        status = 1;
    }
    else {
        try {
            DoomMapViewer viewer(options.getWadFile(), options.getMapName(),
                options.getSkyFlat(), options.getSkyTexture());
            DoomExample example(window, &viewer, options.getWadFile(), !windowOptions.isTitleGiven());
            GuiViewerRequestFileWriter requests(java::File(options.getRequestsFile()));
            if ( !options.getRequestsFile().isEmpty() ) {
                example.setGuiViewerListener(&requests);
            }
            if ( !options.getSelectPath().isEmpty() ) {
                example.getCommandQueue()->push(GuiViewerCommand::selectElement(options.getSelectPath(),
                    options.getSelectType()));
            }
            if ( !options.getCommandsFile().isEmpty() ) {
                example.pollCommands(options.getCommandsFile());
            }
            example.run();
        }
        catch ( const java::IOException& e ) {
            reportError(java::String("Input/Output error: ") + e.getMessage() +
                ". VITRAL has no WAD files: copy yours to etc/wad");
            status = 1;
        }
        catch ( const java::IllegalStateException& e ) {
            reportError(e.getMessage());
            status = 1;
        }
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return status;
}
