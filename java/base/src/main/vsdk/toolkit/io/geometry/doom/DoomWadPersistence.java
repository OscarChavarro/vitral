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
import vsdk.toolkit.io.music.DmxGusPatchTablePersistence;
import vsdk.toolkit.io.music.DmxInstrumentBankPersistence;
import vsdk.toolkit.io.music.MusPersistence;
import vsdk.toolkit.io.sound.DmxPcSpeakerPersistence;
import vsdk.toolkit.io.sound.DmxSoundPersistence;

/**
Reads a whole WAD file of the Doom engine: its header, the contents of every
lump with the reader of its kind (DoomLumpKinds), and its directory, so that
a MonitoredPersistenceElement describes all of its bytes.

Each lump is read inside a label named as the lump, whose type is the class
of what its reader gives (RGBColorPalette[] for PLAYPAL, DoomColorMaps), or
else the name of its kind ("map", "flat"...). A map is its marker and the lumps
that follow it, read with the readers of DoomMapPersistence; inside it,
LINEDEFS, SIDEDEFS, VERTEXES and SECTORS are grouped in a label named
GEOMETRY, and SEGS, SSECTORS and NODES, the 2D BSP of the map (DoomBspTree),
in one named BSP_2D. SECTORS is read with the geometry, before the BSP that
is before it in the file, so the range of GEOMETRY holds that of BSP_2D. PNAMES is read
before the other lumps, since the texture definitions name its patches.
Markers are not read, demos are read by DoomDemoPersistence, and a lump that its reader
refuses (a lump named as a picture that is not one, a map of Hexen) stays as
what was read of it. The header and the directory that can not be read
throw IOException.
*/
public final class DoomWadPersistence
{
    private static final String CONTENTS_TYPE = "vsdk.toolkit.io.geometry.doom.wad.WadLump[]";
    private static final String DEMO_TYPE = "vsdk.toolkit.physics.doom.DoomDemo";
    private static final String PALETTES_TYPE = "vsdk.toolkit.media.RGBColorPalette[]";
    private static final String COLOR_MAPS_TYPE = "vsdk.toolkit.media.doom.DoomColorMaps";
    private static final String TEXT_SCREEN_TYPE = "vsdk.toolkit.media.doom.DoomTextScreen";
    private static final String GEOMETRY_TYPE = "mapGeometry";
    private static final String BSP_2D_TYPE = "vsdk.toolkit.environment.geometry.doom.DoomBspTree";
    public static final String GEOMETRY = "Geometry";
    public static final String BSP_2D = "Bsp2D";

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

        ArrayList<String> patchNames = new ArrayList<String>();
        PersistenceLabel contentsLabel = wad.startLabel(CONTENTS_TYPE, "contents");
        for ( int k = 0; k < order.size(); k++ ) {
            final int index = order.get(k);
            final int kind = kinds.get(index);
            final WadLump lump = directory.getLump(index);
            if ( kind == DoomLumpKinds.MARKER || kind == DoomLumpKinds.MAP_DATA ||
                 (kind != DoomLumpKinds.MAP && lump.getSize() <= 0) ) {
                continue;
            }
            PersistenceLabel label = wad.startLabel(labelType(kind), lump.getName());
            try {
                importLump(wad, directory, index, kind, patchNames);
            }
            catch ( IOException e ) {
                // The lump stays as what was read of it
            }
            wad.endLabel(label);
        }
        wad.endLabel(contentsLabel);
        return directory;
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
            default:
                return DoomLumpKinds.getName(kind);
        }
    }

    /**
    The contents of a lump, with the reader of its kind
    */
    private static void importLump(PersistenceElement wad, WadDirectory directory, int index, int kind,
                                   ArrayList<String> patchNames) throws IOException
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
                DmxGusPatchTablePersistence.importPatchTable(wad, size);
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
        PersistenceLabel geometryLabel = wad.startLabel(GEOMETRY_TYPE, GEOMETRY);
        DoomMapPersistence.importLineDefs(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.LINE_DEFS_LUMP));
        DoomMapPersistence.importSideDefs(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.SIDE_DEFS_LUMP));
        DoomMapPersistence.importVertices(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.VERTEXES_LUMP));
        final ArrayList<DoomSector> sectors = DoomMapPersistence.importSectors(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.SECTORS_LUMP));
        wad.endLabel(geometryLabel);
        PersistenceLabel bspLabel = wad.startLabel(BSP_2D_TYPE, BSP_2D);
        DoomMapPersistence.importSegs(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.SEGS_LUMP));
        DoomMapPersistence.importSubSectors(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.SUB_SECTORS_LUMP));
        DoomMapPersistence.importNodes(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.NODES_LUMP));
        wad.endLabel(bspLabel);
        DoomMapPersistence.importReject(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.REJECT_LUMP), sectors.size());
        DoomMapPersistence.importBlockMap(wad,
            seekMapLump(wad, directory, marker, DoomMapPersistence.BLOCK_MAP_LUMP));
    }
}
