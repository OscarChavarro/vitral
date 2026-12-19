package vsdk.toolkit.io.geometry.doom.wad;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.geometry.doom.DoomMapPersistence;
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

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DoomLumpKinds, with their helpers.
*/
class DoomLumpKindsTest
{
    static WadDirectory directoryOf(String[] names, int count)
    {
        ArrayList<WadLump> lumps = new ArrayList<WadLump>();
        for ( int i = 0; i < count; i++ ) {
            lumps.add(new WadLump(names[i], 0, 0));
        }
        return new WadDirectory("IWAD", lumps);
    }

    /**
    Says whether there was an object
    */
    static boolean exists(Object object)
    {
        return object != null;
    }

    /**
    Whether the reader of the kind reads the lump: the maps with the lumps that follow them, the textures with the
    names of the patches. The markers and the lumps of the maps are read by nothing.
    */
    static boolean readLump(PersistenceElement wad, WadDirectory directory, int index, int kind,
                            DoomPatchNames patchNames) throws IOException
    {
        final WadLump lump = directory.getLump(index);
        if ( kind == DoomLumpKinds.MAP ) {
            final DoomMap map = DoomMapPersistence.importMap(wad, directory, index,
                new DoomSkyBackground("F_SKY1", "SKY1"));
            return map.getName().equals(lump.getName());
        }
        if ( kind == DoomLumpKinds.MARKER || kind == DoomLumpKinds.MAP_DATA ) {
            return true;
        }
        wad.seek(lump.getPosition());
        final int size = lump.getSize();
        switch ( kind ) {
          case DoomLumpKinds.PALETTE:
            return exists(DoomPalettePersistence.importPalette(wad, size));
          case DoomLumpKinds.COLOR_MAPS:
            return exists(DoomColorMapPersistence.importColorMaps(wad, size));
          case DoomLumpKinds.TEXT_SCREEN:
            return exists(DoomTextScreenPersistence.importTextScreen(wad, size));
          case DoomLumpKinds.TEXTURE_DEFINITIONS:
            return DoomTextureDefinitionPersistence.importTextureDefinitions(wad, size, patchNames).size() > 0;
          case DoomLumpKinds.PATCH_NAMES:
            return DoomTextureDefinitionPersistence.importPatchNames(wad, size).getCount() > 0;
          case DoomLumpKinds.FLAT:
            return !DoomPicturePersistence.importFlat(wad, size).isEmpty();
          case DoomLumpKinds.SPRITE:
          case DoomLumpKinds.WALL_PATCH:
          case DoomLumpKinds.PICTURE:
          case DoomLumpKinds.HUD_PICTURE:
          case DoomLumpKinds.GUI_PICTURE:
          case DoomLumpKinds.FONT_PICTURE:
            return !DoomPicturePersistence.importPicture(wad, size).isEmpty();
          case DoomLumpKinds.SOUND:
            return exists(DmxSoundPersistence.importSound(wad, size));
          case DoomLumpKinds.PC_SPEAKER_SOUND:
            return exists(DmxPcSpeakerPersistence.importSound(wad, size));
          case DoomLumpKinds.MUSIC: {
            MusPersistence reader = new MusPersistence();
            return exists(reader.importMus(wad, size));
          }
          case DoomLumpKinds.DEMO:
            // The demos are the commands of a game, whose reader is not in VITRAL
            return size > 0;
          case DoomLumpKinds.INSTRUMENT_BANK:
            return exists(DmxInstrumentBankPersistence.importInstrumentBank(wad, size));
          case DoomLumpKinds.GUS_PATCHES:
            return exists(DmxGusPatchMapPersistence.importPatchMap(wad, size,
                DmxGusPatchMapPersistence.WHOLE_MEMORY));
          default:
            return false;
        }
    }

    @Test
    void classifiesTheLumpsByTheirNamesAndTheirPlaces()
    {
        // Arrange: a map, the flats with a section inside, the sprites, and lumps with names
        final String[] names = { "PLAYPAL", "E1M1", "THINGS", "BLOCKMAP", "DEMO1", "F_START", "F1_START",
                                 "FLOOR0_1", "F1_END", "F_END", "S_START", "TROOA1", "S_END", "DSPISTOL",
                                 "DPPISTOL", "D_E1M1", "THINGS", "TITLEPIC", "MAP01", "SEGS", "GENMIDI",
                                 "DMXGUS", "ENDOOM", "COLORMAP", "TEXTURE2", "PNAMES", "STBAR",
                                 "M_DOOM", "WIMAP0", "END0", "ENDPIC", "STCFN065",
                                 "CREDIT", "HELP1", "INTERPIC", "VICTORY2",
                                 "PFUB1", "PFUB2", "AMMNUM0", "BRDR_TL" };
        final int count = names.length;
        final WadDirectory directory = directoryOf(names, count);

        // Action
        final ArrayList<Integer> kinds = DoomLumpKinds.classify(directory);

        // Assert: a THINGS after other lumps than a map is a picture
        final int[] expected = { DoomLumpKinds.PALETTE, DoomLumpKinds.MAP, DoomLumpKinds.MAP_DATA,
                                 DoomLumpKinds.MAP_DATA, DoomLumpKinds.DEMO, DoomLumpKinds.MARKER,
                                 DoomLumpKinds.MARKER, DoomLumpKinds.FLAT, DoomLumpKinds.MARKER,
                                 DoomLumpKinds.MARKER, DoomLumpKinds.MARKER, DoomLumpKinds.SPRITE,
                                 DoomLumpKinds.MARKER, DoomLumpKinds.SOUND, DoomLumpKinds.PC_SPEAKER_SOUND,
                                 DoomLumpKinds.MUSIC, DoomLumpKinds.PICTURE, DoomLumpKinds.GUI_PICTURE,
                                 DoomLumpKinds.MAP, DoomLumpKinds.MAP_DATA, DoomLumpKinds.INSTRUMENT_BANK,
                                 DoomLumpKinds.GUS_PATCHES, DoomLumpKinds.TEXT_SCREEN, DoomLumpKinds.COLOR_MAPS,
                                 DoomLumpKinds.TEXTURE_DEFINITIONS, DoomLumpKinds.PATCH_NAMES,
                                 DoomLumpKinds.HUD_PICTURE, DoomLumpKinds.GUI_PICTURE, DoomLumpKinds.GUI_PICTURE,
                                 DoomLumpKinds.GUI_PICTURE, DoomLumpKinds.GUI_PICTURE, DoomLumpKinds.FONT_PICTURE,
                                 DoomLumpKinds.GUI_PICTURE, DoomLumpKinds.GUI_PICTURE, DoomLumpKinds.GUI_PICTURE,
                                 DoomLumpKinds.GUI_PICTURE, DoomLumpKinds.GUI_PICTURE, DoomLumpKinds.GUI_PICTURE,
                                 DoomLumpKinds.GUI_PICTURE, DoomLumpKinds.GUI_PICTURE };
        expectEq(count, kinds.size());
        for ( int i = 0; i < count; i++ ) {
            expectEq(expected[i], kinds.get(i), names[i] + " is " + DoomLumpKinds.getName(kinds.get(i)));
        }
        expectTrue(DoomLumpKinds.getName(DoomLumpKinds.PC_SPEAKER_SOUND).equals("pcSpeakerSound"));
    }

    @Test
    void everyLumpOfTheIwadOfDoomIsReadByTheReaderOfItsKind() throws IOException
    {
        // Arrange
        final String path = DoomTestWads.pathOf("doom.wad");
        if ( !new File(path).isFile() ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }
        FilePersistenceElement in = new FilePersistenceElement(new File(path));
        final WadDirectory directory = WadArchivePersistence.importDirectory(in);
        final WadLump pnames = directory.getLump(directory.findLump("PNAMES"));
        in.seek(pnames.getPosition());
        final DoomPatchNames patchNames =
            DoomTextureDefinitionPersistence.importPatchNames(in, pnames.getSize());

        // Action
        final ArrayList<Integer> kinds = DoomLumpKinds.classify(directory);
        int[] counts = new int[DoomLumpKinds.KINDS];
        StringBuilder notRead = new StringBuilder();
        for ( int i = 0; i < directory.getLumpCount(); i++ ) {
            boolean read = false;
            try {
                read = readLump(in, directory, i, kinds.get(i), patchNames);
            }
            catch ( IOException e ) {
                read = false;
            }
            if ( read ) {
                counts[kinds.get(i)]++;
            }
            else {
                notRead.append(directory.getLump(i).getName() + " (" + DoomLumpKinds.getName(kinds.get(i)) + ") ");
            }
        }
        in.close();

        // Assert: the IWAD of Doom has lumps of every kind but pictures without a kind of their own, all of them read
        expectTrue(notRead.length() == 0, notRead.toString());
        for ( int kind = 0; kind < DoomLumpKinds.KINDS; kind++ ) {
            if ( kind != DoomLumpKinds.PICTURE ) {
                expectGt(counts[kind], 0, DoomLumpKinds.getName(kind));
            }
        }
        expectEq(0, counts[DoomLumpKinds.PICTURE]);
        expectEq(1, counts[DoomLumpKinds.PALETTE]);
        expectEq(10 * counts[DoomLumpKinds.MAP], counts[DoomLumpKinds.MAP_DATA]);
    }
}
