#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"


DoomMapDynamicState::DoomMapDynamicState(const DoomMap &map)
    : floors(), ceilings(), floorFlats(), sectorSpecials(), versions(), lineSpecials(), textures(), sideSectors()
{
    long i;
    for (i = 0; i < map.getSectors().size(); i++)
    {
        const DoomSector &sector = map.getSectors().get(i);
        floors.add(sector.getFloorHeight() << FixedPointDefs::FRACBITS);
        ceilings.add(sector.getCeilingHeight() << FixedPointDefs::FRACBITS);
        floorFlats.add(sector.getFloorFlat());
        sectorSpecials.add(sector.getSpecial());
        versions.add(0);
    }
    for (i = 0; i < map.getLines().size(); i++)
    {
        lineSpecials.add(map.getLines().get(i).getSpecial());
    }
    for (i = 0; i < map.getLineSides().size(); i++)
    {
        const DoomLineSide &side = map.getLineSides().get(i);
        textures.add(side.getUpperTexture());
        textures.add(side.getMiddleTexture());
        textures.add(side.getLowerTexture());
        sideSectors.add(side.getSector());
    }
}

void DoomMapDynamicState::markChanged(long sector)
{
    if (sector >= 0 && sector < versions.size())
    {
        versions.set(sector, versions.get(sector) + 1);
    }
}

void DoomMapDynamicState::setFloorZ(long sector, fixed_t z)
{
    if (floors.get(sector) != z)
    {
        floors.set(sector, z);
        markChanged(sector);
    }
}

void DoomMapDynamicState::setCeilingZ(long sector, fixed_t z)
{
    if (ceilings.get(sector) != z)
    {
        ceilings.set(sector, z);
        markChanged(sector);
    }
}

void DoomMapDynamicState::setFloorFlat(long sector, const String &flat)
{
    if (!floorFlats.get(sector).equals(flat))
    {
        floorFlats.set(sector, flat);
        markChanged(sector);
    }
}

void DoomMapDynamicState::setTexture(long side, long part, const String &texture)
{
    if (!textures.get(side * 3 + part).equals(texture))
    {
        textures.set(side * 3 + part, texture);
        markChanged(sideSectors.get(side));
    }
}
