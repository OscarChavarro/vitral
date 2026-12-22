#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomLumpKinds.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomColorMapPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPalettePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextScreenPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomTextureDefinitionPersistence.h"
#include "vsdk/toolkit/io/music/doom/DmxGusPatchMapPersistence.h"
#include "vsdk/toolkit/io/music/doom/DmxInstrumentBankPersistence.h"
#include "vsdk/toolkit/io/music/doom/MusPersistence.h"
#include "vsdk/toolkit/io/sound/DmxPcSpeakerPersistence.h"
#include "vsdk/toolkit/io/sound/DmxSoundPersistence.h"
#include "vsdk/toolkit/media/doom/DoomColorMaps.h"
#include "vsdk/toolkit/media/doom/DoomTextScreen.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSound.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomLumpKinds, with their helpers.
*/
class DoomLumpKindsTest
{
  protected:
    static WadDirectory directoryOf(const char *const *names, long count);

    /**
    Whether the reader of the kind reads the lump: the maps with the lumps that follow them, the textures with the
    names of the patches. The markers and the lumps of the maps are read by nothing.
    */
    static BOOLEAN readLump(PersistenceElement &wad, const WadDirectory &directory, long index, long kind,
                         const DoomPatchNames &patchNames);
};

/**
Deletes the object and says whether there was one

C++ port note: a function template of the file, not a member template of the
fixture (Turbo C++ 3.0 has no member templates)
*/
template <class T>
static BOOLEAN exists(T *object)
{
    const BOOLEAN found = object != NULL;
    delete object;
    return found;
}

WadDirectory DoomLumpKindsTest::directoryOf(const char *const *names, long count)
{
    ArrayList<WadLump> lumps;
    for (long i = 0; i < count; i++)
    {
        lumps.add(WadLump(names[i], 0, 0));
    }
    return WadDirectory("IWAD", lumps);
}

BOOLEAN DoomLumpKindsTest::readLump(PersistenceElement &wad, const WadDirectory &directory, long index, long kind,
                                  const DoomPatchNames &patchNames)
{
    const WadLump &lump = directory.getLump(index);
    // C++ port note: a reader that fails (an IOException of the cpp port)
    // reports the problem, and the lump is not read
    String problem;
    ArrayList<DoomTextureDefinition> definitions;
    DoomPatchNames names;
    DoomPicture picture;

    if (kind == DoomLumpKinds::MAP)
    {
        DoomMap map;
        return DoomMapPersistence::importMap(wad, directory, index, DoomSkyBackground("F_SKY1", "SKY1"), &map,
                                             &problem) &&
               map.getName().equals(lump.getName());
    }
    if (kind == DoomLumpKinds::MARKER || kind == DoomLumpKinds::MAP_DATA)
    {
        return TRUE;
    }
    wad.seek(lump.getPosition());
    const long size = lump.getSize();
    switch (kind)
    {
        case DoomLumpKinds::PALETTE:
            return exists(DoomPalettePersistence::importPalette(wad, size, &problem));
        case DoomLumpKinds::COLOR_MAPS:
            return exists(DoomColorMapPersistence::importColorMaps(wad, size, &problem));
        case DoomLumpKinds::TEXT_SCREEN:
            return exists(DoomTextScreenPersistence::importTextScreen(wad, size, &problem));
        case DoomLumpKinds::TEXTURE_DEFINITIONS:
            return DoomTextureDefinitionPersistence::importTextureDefinitions(wad, size, patchNames, &definitions,
                                                                              &problem) &&
                   definitions.size() > 0;
        case DoomLumpKinds::PATCH_NAMES:
            return DoomTextureDefinitionPersistence::importPatchNames(wad, size, &names, &problem) && names.getCount() > 0;
        case DoomLumpKinds::FLAT:
            return DoomPicturePersistence::importFlat(wad, size, &picture, &problem) && !picture.isEmpty();
        case DoomLumpKinds::SPRITE:
        case DoomLumpKinds::WALL_PATCH:
        case DoomLumpKinds::PICTURE:
        case DoomLumpKinds::HUD_PICTURE:
        case DoomLumpKinds::GUI_PICTURE:
        case DoomLumpKinds::FONT_PICTURE:
            return DoomPicturePersistence::importPicture(wad, size, &picture, &problem) && !picture.isEmpty();
        case DoomLumpKinds::SOUND:
            return exists(DmxSoundPersistence::importSound(wad, size, &problem));
        case DoomLumpKinds::PC_SPEAKER_SOUND:
            return exists(DmxPcSpeakerPersistence::importSound(wad, size, &problem));
        case DoomLumpKinds::MUSIC:
        {
            MusPersistence reader;
            return exists(reader.importMus(wad, size, &problem));
        }
        case DoomLumpKinds::DEMO:
            // The demos are the commands of a game, whose reader is not in VITRAL
            return size > 0;
        case DoomLumpKinds::INSTRUMENT_BANK:
            return exists(DmxInstrumentBankPersistence::importInstrumentBank(wad, size, &problem));
        case DoomLumpKinds::GUS_PATCHES:
            return exists(DmxGusPatchMapPersistence::importPatchMap(wad, size,
                                                                    DmxGusPatchMapPersistence::WHOLE_MEMORY,
                                                                    &problem));
        default:
            return FALSE;
    }
}

TEST_F(DoomLumpKindsTest, ClassifiesTheLumpsByTheirNamesAndTheirPlaces)
{
    // Arrange: a map, the flats with a section inside, the sprites, and lumps with names
    const char *const names[] = { "PLAYPAL", "E1M1", "THINGS", "BLOCKMAP", "DEMO1", "F_START", "F1_START",
                                  "FLOOR0_1", "F1_END", "F_END", "S_START", "TROOA1", "S_END", "DSPISTOL",
                                  "DPPISTOL", "D_E1M1", "THINGS", "TITLEPIC", "MAP01", "SEGS", "GENMIDI",
                                  "DMXGUS", "ENDOOM", "COLORMAP", "TEXTURE2", "PNAMES", "STBAR",
                                  "M_DOOM", "WIMAP0", "END0", "ENDPIC", "STCFN065", "CREDIT", "HELP1",
                                  "INTERPIC", "VICTORY2", "PFUB1", "PFUB2", "AMMNUM0", "BRDR_TL" };
    const long count = sizeof(names) / sizeof(names[0]);
    const WadDirectory directory = directoryOf(names, count);

    // Action
    const ArrayList<long> kinds = DoomLumpKinds::classify(directory);

    // Assert: a THINGS after other lumps than a map is a picture
    const long expected[] = { DoomLumpKinds::PALETTE, DoomLumpKinds::MAP, DoomLumpKinds::MAP_DATA,
                             DoomLumpKinds::MAP_DATA, DoomLumpKinds::DEMO, DoomLumpKinds::MARKER,
                             DoomLumpKinds::MARKER, DoomLumpKinds::FLAT, DoomLumpKinds::MARKER,
                             DoomLumpKinds::MARKER, DoomLumpKinds::MARKER, DoomLumpKinds::SPRITE,
                             DoomLumpKinds::MARKER, DoomLumpKinds::SOUND, DoomLumpKinds::PC_SPEAKER_SOUND,
                             DoomLumpKinds::MUSIC, DoomLumpKinds::PICTURE, DoomLumpKinds::GUI_PICTURE,
                             DoomLumpKinds::MAP, DoomLumpKinds::MAP_DATA, DoomLumpKinds::INSTRUMENT_BANK,
                             DoomLumpKinds::GUS_PATCHES, DoomLumpKinds::TEXT_SCREEN, DoomLumpKinds::COLOR_MAPS,
                             DoomLumpKinds::TEXTURE_DEFINITIONS, DoomLumpKinds::PATCH_NAMES,
                             DoomLumpKinds::HUD_PICTURE, DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::GUI_PICTURE,
                             DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::FONT_PICTURE,
                             DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::GUI_PICTURE,
                             DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::GUI_PICTURE,
                             DoomLumpKinds::GUI_PICTURE, DoomLumpKinds::GUI_PICTURE };
    ASSERT_EQ(count, kinds.size());
    for (long i = 0; i < count; i++)
    {
        if (!EXPECT_EQ(expected[i], kinds.get(i)))
        {
            printf("%s is %s\n", names[i], DoomLumpKinds::getName(kinds.get(i)).c_str());
        }
    }
    EXPECT_TRUE(DoomLumpKinds::getName(DoomLumpKinds::PC_SPEAKER_SOUND).equals("pcSpeakerSound"));
}

TEST_F(DoomLumpKindsTest, EveryLumpOfTheIwadOfDoomIsReadByTheReaderOfItsKind)
{
    // Arrange
    const String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == NULL)
    {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }
    String problem;
    WadDirectory directory;
    ASSERT_TRUE(WadArchivePersistence::importDirectory(*in, &directory, &problem));
    const WadLump &pnames = directory.getLump(directory.findLump("PNAMES"));
    in->seek(pnames.getPosition());
    DoomPatchNames patchNames;
    ASSERT_TRUE(DoomTextureDefinitionPersistence::importPatchNames(*in, pnames.getSize(), &patchNames, &problem));

    // Action
    const ArrayList<long> kinds = DoomLumpKinds::classify(directory);
    long counts[DoomLumpKinds::KINDS] = { 0 };
    String notRead;
    for (long i = 0; i < directory.getLumpCount(); i++)
    {
        const BOOLEAN read = readLump(*in, directory, i, kinds.get(i), patchNames);
        if (read)
        {
            counts[kinds.get(i)]++;
        }
        else
        {
            notRead += directory.getLump(i).getName();
            notRead += " (";
            notRead += DoomLumpKinds::getName(kinds.get(i));
            notRead += ") ";
        }
    }
    in->close();
    delete in;

    // Assert: the IWAD of Doom has lumps of every kind but pictures without a kind of their own, all of them read
    if (!EXPECT_TRUE(notRead.isEmpty()))
    {
        printf("%s\n", notRead.c_str());
    }
    for (long kind = 0; kind < DoomLumpKinds::KINDS; kind++)
    {
        if (kind != DoomLumpKinds::PICTURE && !EXPECT_GT(counts[kind], 0))
        {
            printf("%s\n", DoomLumpKinds::getName(kind).c_str());
        }
    }
    EXPECT_EQ(0, counts[DoomLumpKinds::PICTURE]);
    EXPECT_EQ(1, counts[DoomLumpKinds::PALETTE]);
    EXPECT_EQ(10 * counts[DoomLumpKinds::MAP], counts[DoomLumpKinds::MAP_DATA]);
}

VITRAL_TEST_MAIN()
