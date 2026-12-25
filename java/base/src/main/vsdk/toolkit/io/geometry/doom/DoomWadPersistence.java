package vsdk.toolkit.io.geometry.doom;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.io.geometry.doom.wad.DoomLumpKinds;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.geometry.doom.wad.WadHeader;
import vsdk.toolkit.io.geometry.doom.wad.WadLump;
import vsdk.toolkit.io.image.doom.DoomColorMapPersistence;
import vsdk.toolkit.io.image.doom.DoomPalettePersistence;
import vsdk.toolkit.io.image.doom.DoomPicturePersistence;
import vsdk.toolkit.io.image.doom.DoomTextScreenPersistence;
import vsdk.toolkit.io.image.doom.DoomTextureDefinitionPersistence;
import vsdk.toolkit.io.music.doom.DmxGusPatchMapPersistence;
import vsdk.toolkit.io.music.doom.DmxInstrumentBankPersistence;
import vsdk.toolkit.io.music.doom.MusPersistence;
import vsdk.toolkit.io.sound.DmxPcSpeakerPersistence;
import vsdk.toolkit.io.sound.DmxSoundPersistence;
import vsdk.toolkit.media.doom.DoomPatchNames;

/**
Reads a whole WAD file of the Doom engine: its header, the contents of every
lump with the reader of its kind (DoomLumpKinds), and its directory, so that
a MonitoredPersistenceElement describes all of its bytes.

Each lump is read inside a label named as the lump, whose type is the class
of what its reader gives (RGBColorPalette[] for PLAYPAL, DoomColorMaps), or
else the name of its kind ("map", "flat"...). A map is its marker and the lumps
that follow it, read with the readers of DoomMapPersistence; inside it,
LINEDEFS, SIDEDEFS, VERTEXES and SECTORS are grouped in a label named
Geometry, and SEGS, SSECTORS and NODES, the 2D BSP of the map (DoomBspTree),
in one named Bsp2D. SECTORS is read with the geometry, before the BSP that
is before it in the file, so the range of Geometry holds that of Bsp2D. PNAMES is read
before the other lumps, since the texture definitions name its patches.

The lumps of contents are put in folders by their kind, which the directory
tells without reading the maps: the maps in a label named Levels, the flats
(between F_START and F_END) in one named FlatTextures, and the patches of the
walls (between P_START and P_END), the pieces that TEXTURE1 and TEXTURE2 put
together into the textures of the walls, in one named WallTextures, the
sprites (between S_START and S_END) in one named Sprites, the pictures of the
HUD (ST*: the status bar, its digits, keys and faces) in one named HUD, the
characters of the font of the messages (STCFN*) in one named FONT, the
pictures of the GUI (the menus, M_*, the screens between two maps, WI*, and
the ones of the end of the game, END*, the digits of the ammunition, AMMNUM*,
the border of the view, BRDR*, the title, TITLEPIC, and the other screens,
CREDIT, HELP1, INTERPIC, VICTORY2, PFUB1 and PFUB2) and the screen of text that
the game leaves at its end (ENDOOM) in one named GUI, the demos in one named
Demos, the sounds, the digitized ones (DS*) and those of the PC speaker (DP*),
in one named Sounds, and the music (D_*), which is read as the events of MIDI,
in one named MIDI, and the tables that make the textures of the walls out of
their patches (TEXTURE1, TEXTURE2 and PNAMES), in one named Patches. The other
lumps are directly in contents.
The lumps of a folder are read one after the other, in the order of the
directory (PNAMES before the others), when the first of them comes, so a folder need not be contiguous in
the file: in DOOM.WAD the music (D_*) lies between runs of sounds, and the
GUI, from ENDOOM to the last WI*, holds the maps, the sounds and the HUD, which
holds the font, as Geometry holds Bsp2D.
Markers are not read, demos are read by DoomDemoPersistence, and a lump that its reader
refuses (a lump named as a picture that is not one, a map of Hexen) stays as
what was read of it. The header and the directory that can not be read
throw IOException.
*/
public final class DoomWadPersistence
{
    private static final String CONTENTS_TYPE = "vsdk.toolkit.io.geometry.doom.wad.WadLump[]";
    private static final String DEMO_TYPE = "vsdk.toolkit.physics.doom.DoomDemo";
    private static final String PALETTES_TYPE = "vsdk.toolkit.media.palette.RGBColorPalette[]";
    private static final String COLOR_MAPS_TYPE = "vsdk.toolkit.media.doom.DoomColorMaps";
    private static final String TEXT_SCREEN_TYPE = "vsdk.toolkit.media.doom.DoomTextScreen";
    private static final String GEOMETRY_TYPE = "mapGeometry";
    private static final String BSP_2D_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspTree";
    public static final String GEOMETRY = "Geometry";
    public static final String BSP_2D = "Bsp2D";
    private static final String LEVELS_TYPE = "maps";
    private static final String FLAT_TEXTURES_TYPE = "flats";
    private static final String WALL_TEXTURES_TYPE = "wallPatches";
    private static final String SPRITES_TYPE = "sprites";
    private static final String HUD_TYPE = "hudPictures";
    private static final String GUI_TYPE = "guiPictures";
    private static final String FONT_TYPE = "fontPictures";
    private static final String DEMOS_TYPE = "demos";
    private static final String SOUNDS_TYPE = "sounds";
    private static final String MIDI_TYPE = "songs";
    private static final String PATCHES_TYPE = "patchTables";
    private static final String PATCH_NAMES_TYPE = "vsdk.toolkit.media.doom.DoomPatchNames";
    private static final String TEXTURE_DEFINITIONS_TYPE = "vsdk.toolkit.media.doom.DoomTextureDefinition[]";
    private static final String MUSIC_TYPE = "vsdk.toolkit.media.music.MidiSequence";
    private static final String INSTRUMENT_BANK_TYPE =
        "vsdk.toolkit.media.music.synthesis.FmInstrumentBank";
    public static final String LEVELS = "Levels";
    public static final String FLAT_TEXTURES = "FlatTextures";
    public static final String WALL_TEXTURES = "WallTextures";
    public static final String SPRITES = "Sprites";
    public static final String HUD = "HUD";
    public static final String GUI = "GUI";
    public static final String FONT = "FONT";
    public static final String DEMOS = "Demos";
    public static final String SOUNDS = "Sounds";
    public static final String MIDI = "MIDI";
    public static final String PATCHES = "Patches";

    private DoomWadPersistence()
    {
    }

    /**
    Reads the file and returns its directory
    */
    public static WadDirectory importWad(PersistenceElement wad) throws IOException
    {
        final WadHeader header = WadArchivePersistence.importHeader(wad);
        wad.seek(header.getDirectoryPosition());
        final WadDirectory directory = WadArchivePersistence.importEntries(wad, header);
        final ArrayList<Integer> kinds = DoomLumpKinds.classify(directory);

        ArrayList<Integer> order = new ArrayList<Integer>();
        final int patchNamesLump = directory.findLump("PNAMES");
        if ( patchNamesLump >= 0 ) {
            order.add(patchNamesLump);
        }
        for ( int i = 0; i < directory.getLumpCount(); i++ ) {
            if ( i != patchNamesLump ) {
                order.add(i);
            }
        }

        DoomPatchNames patchNames = new DoomPatchNames();
        ArrayList<String> foldersRead = new ArrayList<String>();
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel contentsLabelRef = wad.startLabel(CONTENTS_TYPE, "contents");
        for ( int k = 0; k < order.size(); k++ ) {
            final int index = order.get(k);
            final int kind = kinds.get(index);
            final String folder = folderOf(kind);
            if ( !isRead(directory, kinds, index) || foldersRead.contains(folder) ) {
                continue;
            }
            // One label per entry of contents, opened here, so that each entry is an iteration of this loop
            /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
            PersistenceLabel labelRef = wad.startLabel(folder == null ? labelType(kind) : folderType(kind),
                folder == null ? directory.getLump(index).getName() : folder);
            if ( folder == null ) {
                tryImportLump(wad, directory, index, kind, patchNames);
            }
            else {
                foldersRead.add(folder);
                importFolder(wad, directory, kinds, order, k, patchNames);
            }
            wad.endLabel(labelRef);
        }
        wad.endLabel(contentsLabelRef);
        return directory;
    }

    /**
    The lumps of the folder of the lump that is at a place of the order, from it, each one inside a label named
    as the lump
    */
    private static void importFolder(PersistenceElement wad, WadDirectory directory, ArrayList<Integer> kinds,
                                     ArrayList<Integer> order, int first, DoomPatchNames patchNames)
        throws IOException
    {
        final String folder = folderOf(kinds.get(order.get(first)));
        for ( int k = first; k < order.size(); k++ ) {
            final int i = order.get(k);
            if ( isRead(directory, kinds, i) && folder.equals(folderOf(kinds.get(i))) ) {
                /// BORROW: label of the persistence element; valid until `endLabel`, which releases
                /// it.
                PersistenceLabel labelRef = wad.startLabel(labelType(kinds.get(i)), directory.getLump(i).getName());
                tryImportLump(wad, directory, i, kinds.get(i), patchNames);
                wad.endLabel(labelRef);
            }
        }
    }

    /**
    Whether a lump is read: markers, the lumps of a map (read with its marker)
    and empty lumps are not
    */
    private static boolean isRead(WadDirectory directory, ArrayList<Integer> kinds, int index)
    {
        final int kind = kinds.get(index);
        return kind != DoomLumpKinds.MARKER && kind != DoomLumpKinds.MAP_DATA &&
            (kind == DoomLumpKinds.MAP || directory.getLump(index).getSize() > 0);
    }

    /**
    The folder of contents where the lumps of a kind are put, or null for the
    lumps that are directly in contents
    */
    private static String folderOf(int kind)
    {
        switch ( kind ) {
            case DoomLumpKinds.MAP:
                return LEVELS;
            case DoomLumpKinds.FLAT:
                return FLAT_TEXTURES;
            case DoomLumpKinds.WALL_PATCH:
                return WALL_TEXTURES;
            case DoomLumpKinds.SPRITE:
                return SPRITES;
            case DoomLumpKinds.HUD_PICTURE:
                return HUD;
            case DoomLumpKinds.TEXT_SCREEN:
            case DoomLumpKinds.GUI_PICTURE:
                return GUI;
            case DoomLumpKinds.FONT_PICTURE:
                return FONT;
            case DoomLumpKinds.DEMO:
                return DEMOS;
            case DoomLumpKinds.SOUND:
            case DoomLumpKinds.PC_SPEAKER_SOUND:
                return SOUNDS;
            case DoomLumpKinds.MUSIC:
                return MIDI;
            case DoomLumpKinds.TEXTURE_DEFINITIONS:
            case DoomLumpKinds.PATCH_NAMES:
                return PATCHES;
            default:
                return null;
        }
    }

    /**
    The type of the label of the folder of a kind: what its lumps are
    */
    private static String folderType(int kind)
    {
        switch ( kind ) {
            case DoomLumpKinds.MAP:
                return LEVELS_TYPE;
            case DoomLumpKinds.FLAT:
                return FLAT_TEXTURES_TYPE;
            case DoomLumpKinds.SPRITE:
                return SPRITES_TYPE;
            case DoomLumpKinds.HUD_PICTURE:
                return HUD_TYPE;
            case DoomLumpKinds.TEXT_SCREEN:
            case DoomLumpKinds.GUI_PICTURE:
                return GUI_TYPE;
            case DoomLumpKinds.FONT_PICTURE:
                return FONT_TYPE;
            case DoomLumpKinds.DEMO:
                return DEMOS_TYPE;
            case DoomLumpKinds.SOUND:
            case DoomLumpKinds.PC_SPEAKER_SOUND:
                return SOUNDS_TYPE;
            case DoomLumpKinds.MUSIC:
                return MIDI_TYPE;
            case DoomLumpKinds.TEXTURE_DEFINITIONS:
            case DoomLumpKinds.PATCH_NAMES:
                return PATCHES_TYPE;
            default:
                return WALL_TEXTURES_TYPE;
        }
    }

    /**
    The contents of a lump; a lump that its reader refuses stays as what was
    read of it
    */
    private static void tryImportLump(PersistenceElement wad, WadDirectory directory, int index, int kind,
                                      DoomPatchNames patchNames)
    {
        try {
            importLump(wad, directory, index, kind, patchNames);
        }
        catch ( IOException e ) {
            // The lump stays as what was read of it
        }
    }

    /**
    The type of the label of a lump: the class of what its reader gives, or the name of its kind
    */
    private static String labelType(int kind)
    {
        switch ( kind ) {
            case DoomLumpKinds.PALETTE:
                return PALETTES_TYPE;
            case DoomLumpKinds.COLOR_MAPS:
                return COLOR_MAPS_TYPE;
            case DoomLumpKinds.TEXT_SCREEN:
                return TEXT_SCREEN_TYPE;
            case DoomLumpKinds.DEMO:
                return DEMO_TYPE;
            case DoomLumpKinds.MUSIC:
                return MUSIC_TYPE;
            case DoomLumpKinds.INSTRUMENT_BANK:
                return INSTRUMENT_BANK_TYPE;
            case DoomLumpKinds.PATCH_NAMES:
                return PATCH_NAMES_TYPE;
            case DoomLumpKinds.TEXTURE_DEFINITIONS:
                return TEXTURE_DEFINITIONS_TYPE;
            default:
                return DoomLumpKinds.getName(kind);
        }
    }

    /**
    The contents of a lump, with the reader of its kind
    */
    private static void importLump(PersistenceElement wad, WadDirectory directory, int index, int kind,
                                   DoomPatchNames patchNames) throws IOException
    {
        final WadLump lump = directory.getLump(index);
        final int size = lump.getSize();
        if ( kind == DoomLumpKinds.MAP ) {
            importMapLumps(wad, directory, index);
            return;
        }
        wad.seek(lump.getPosition());
        switch ( kind ) {
            case DoomLumpKinds.PALETTE:
                DoomPalettePersistence.importPalettes(wad, size);
                break;
            case DoomLumpKinds.COLOR_MAPS:
                DoomColorMapPersistence.importColorMaps(wad, size);
                break;
            case DoomLumpKinds.TEXT_SCREEN:
                DoomTextScreenPersistence.importTextScreen(wad, size);
                break;
            case DoomLumpKinds.TEXTURE_DEFINITIONS:
                DoomTextureDefinitionPersistence.importTextureDefinitions(wad, size, patchNames);
                break;
            case DoomLumpKinds.PATCH_NAMES:
                patchNames.addAll(DoomTextureDefinitionPersistence.importPatchNames(wad, size));
                break;
            case DoomLumpKinds.FLAT:
                DoomPicturePersistence.importFlat(wad, size);
                break;
            case DoomLumpKinds.SOUND:
                DmxSoundPersistence.importSound(wad, size);
                break;
            case DoomLumpKinds.PC_SPEAKER_SOUND:
                DmxPcSpeakerPersistence.importSound(wad, size);
                break;
            case DoomLumpKinds.MUSIC:
                new MusPersistence().importMus(wad, size);
                break;
            case DoomLumpKinds.DEMO:
                DoomDemoPersistence.importDemo(wad, size);
                break;
            case DoomLumpKinds.INSTRUMENT_BANK:
                DmxInstrumentBankPersistence.importInstrumentBank(wad, size);
                break;
            case DoomLumpKinds.GUS_PATCHES:
                DmxGusPatchMapPersistence.importPatchMap(wad, size, DmxGusPatchMapPersistence.WHOLE_MEMORY);
                break;
            default:
                DoomPicturePersistence.importPicture(wad, size);
                break;
        }
    }

    /**
    Seeks the lump that is at a distance from the marker of a map, and gives its size
    */
    private static int seekMapLump(PersistenceElement wad, WadDirectory directory, int marker, int distance)
        throws IOException
    {
        final WadLump lump = directory.getLump(marker + distance);
        wad.seek(lump.getPosition());
        return lump.getSize();
    }

    /**
    The lumps of the map of a marker, in the order of the file
    */
    private static void importMapLumps(PersistenceElement wad, WadDirectory directory, int marker)
        throws IOException
    {
        if ( !DoomMapPersistence.isMapMarker(directory, marker) ) {
            throw new IOException("DoomWadPersistence: no map at lump " + marker);
        }
        final int behavior = marker + DoomMapPersistence.BEHAVIOR_LUMP;
        if ( behavior < directory.getLumpCount() &&
             directory.getLump(behavior).getName().equalsIgnoreCase("BEHAVIOR") ) {
            throw new IOException("DoomWadPersistence: " + directory.getLump(marker).getName() +
                " is a map of Hexen");
        }
        DoomMapPersistence.importThings(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.THINGS_LUMP));
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel geometryLabelRef = wad.startLabel(GEOMETRY_TYPE, GEOMETRY);
        DoomMapPersistence.importLineDefs(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.LINE_DEFS_LUMP));
        DoomMapPersistence.importSideDefs(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.SIDE_DEFS_LUMP));
        DoomMapPersistence.importVertices(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.VERTEXES_LUMP));
        final ArrayList<DoomSector> sectors = DoomMapPersistence.importSectors(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.SECTORS_LUMP));
        wad.endLabel(geometryLabelRef);
        /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
        PersistenceLabel bspLabelRef = wad.startLabel(BSP_2D_TYPE, BSP_2D);
        DoomMapPersistence.importSegs(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.SEGS_LUMP));
        DoomMapPersistence.importSubSectors(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.SUB_SECTORS_LUMP));
        DoomMapPersistence.importNodes(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.NODES_LUMP));
        wad.endLabel(bspLabelRef);
        DoomMapPersistence.importReject(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.REJECT_LUMP), sectors.size());
        DoomMapPersistence.importBlockMap(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.BLOCK_MAP_LUMP));
    }
}
