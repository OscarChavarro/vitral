#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapTestScene.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapWallPicker.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"

/*
C++ counterpart of Java's `DoomMapWallPickerTest`, with the rooms of
DoomMapSurfacesTest, and against all the surfaces of E1M1.
*/
static long pick(const char* middle, const Vector3Dd& origin, const Vector3Dd& direction)
{
    DoomMapMedia* images = DoomMapTestScene::media();
    const DoomMap map = DoomMapTestScene::rooms(0, middle, 0, FALSE);
    DoomMapWallPicker picker(map, *images);
    const long picked = picker.pickAlong(Ray(origin, direction));
    delete images;
    return picked;
}

TEST(DoomMapWallPickerTest, ARayMeetsThePartsOfTheWallAndGoesThroughItsOpening)
{
    // Arrange: the wall is at x = 64, with its opening from 16 to 96
    const Vector3Dd west(-1, 0, 0);

    // Action and assert
    EXPECT_EQ(0, pick("-", Vector3Dd(120, 64, 8), west));
    EXPECT_EQ(0, pick("-", Vector3Dd(120, 64, 110), west));
    EXPECT_EQ(DoomMapWallPicker::NONE, pick("-", Vector3Dd(120, 64, 50), west));
}

TEST(DoomMapWallPickerTest, AFloorHidesTheWallBehindIt)
{
    // Action and assert: the first ray meets the floor at x = 110, the second one the wall at the height 2
    EXPECT_EQ(DoomMapWallPicker::NONE, pick("-", Vector3Dd(120, 64, 10), Vector3Dd(-1, 0, -1)));
    EXPECT_EQ(0, pick("-", Vector3Dd(120, 64, 58), Vector3Dd(-1, 0, -1)));
}

TEST(DoomMapWallPickerTest, ARayGoesThroughTheHolesOfAMaskedTexture)
{
    // Arrange: the texture hangs from 96, its column 1 has only holes, and the wall starts at its column 8
    const Vector3Dd west(-1, 0, 0);

    // Action and assert
    EXPECT_EQ(0, pick("MASK", Vector3Dd(120, 64.5, 95.5), west));
    EXPECT_EQ(DoomMapWallPicker::NONE, pick("MASK", Vector3Dd(120, 65.5, 95.5), west));
}

static long pickSector(const Vector3Dd& origin, const Vector3Dd& direction)
{
    DoomMapMedia* images = DoomMapTestScene::media();
    const DoomMap map = DoomMapTestScene::rooms(0, "-", 0, FALSE);
    DoomMapWallPicker picker(map, *images);
    const long picked = picker.pickSectorAlong(Ray(origin, direction));
    delete images;
    return picked;
}

TEST(DoomMapWallPickerTest, TheSectorOfTheSurfaceSeenIsPicked)
{
    // Action and assert: the lower part of the wall faces the right room (sector 0), the floor of the right room,
    // the ceiling of the left room (sector 1), and nothing through the opening of a map without outer walls
    EXPECT_EQ(0, pickSector(Vector3Dd(120, 64, 8), Vector3Dd(-1, 0, 0)));
    EXPECT_EQ(0, pickSector(Vector3Dd(120, 64, 10), Vector3Dd(-1, 0, -1)));
    EXPECT_EQ(1, pickSector(Vector3Dd(10, 64, 50), Vector3Dd(1, 0, 1)));
    EXPECT_EQ(DoomMapWallPicker::NONE, pickSector(Vector3Dd(120, 64, 50), Vector3Dd(-1, 0, 0)));
}

TEST(DoomMapWallPickerTest, TheLineSegmentOfTheWallSeenIsPicked)
{
    // Arrange
    DoomMapMedia* images = DoomMapTestScene::media();
    const DoomMap map = DoomMapTestScene::rooms(0, "-", 0, FALSE);
    DoomMapWallPicker picker(map, *images);

    // Action and assert: the lower part of the wall is on the seg 0, which runs along the front side; a floor and
    // the opening have no seg
    EXPECT_EQ(0, picker.pickLineSegmentAlong(Ray(Vector3Dd(120, 64, 8), Vector3Dd(-1, 0, 0))));
    EXPECT_EQ(DoomMapWallPicker::NONE,
              picker.pickLineSegmentAlong(Ray(Vector3Dd(120, 64, 10), Vector3Dd(-1, 0, -1))));
    EXPECT_EQ(DoomMapWallPicker::NONE,
              picker.pickLineSegmentAlong(Ray(Vector3Dd(120, 64, 50), Vector3Dd(-1, 0, 0))));
    delete images;
}

/**
The distance along a ray to a surface, or Double::MAX_VALUE; its polygon is
convex
*/
static double distanceTo(const DoomSurface& surface, const Ray& ray)
{
    long i;
    const ArrayList<Vector3Dd>& corners = surface.getVertices();
    const Vector3Dd& first = corners.get(0);
    const Vector3Dd normal = corners.get(1).subtract(first).crossProduct(corners.get(2).subtract(first));
    const double facing = normal.dotProduct(ray.getDirection());
    const double distance = facing == 0.0 ? -1.0 : normal.dotProduct(first.subtract(ray.getOrigin())) / facing;
    if ( distance < 0.0 ) {
        return Double::MAX_VALUE;
    }
    const Vector3Dd point = ray.getOrigin().add(ray.getDirection().multiply(distance));
    for ( i = 0; i < corners.size(); i++ ) {
        const Vector3Dd along = corners.get((i + 1) % corners.size()).subtract(corners.get(i));
        if ( along.crossProduct(point.subtract(corners.get(i))).dotProduct(normal) < 0.0 ) {
            return Double::MAX_VALUE;
        }
    }
    return distance;
}

/**
The distance in the plan from a point to the line of a side
*/
static double distanceToSide(const DoomMap& map, long lineSide, const Vector3Dd& point)
{
    long i;
    double nearest = Double::MAX_VALUE;
    for ( i = 0; i < map.getLines().size(); i++ ) {
        const DoomLine& line = map.getLines().get(i);
        if ( line.getSide(0) != lineSide && line.getSide(1) != lineSide ) {
            continue;
        }
        const Vector2Di& start = map.getVertices().get(line.getStartVertex());
        const Vector2Di along = map.getVertices().get(line.getEndVertex()).subtract(start);
        const double cross = along.x() * (point.y() - start.y()) - along.y() * (point.x() - start.x());
        nearest = Math::min(nearest, Math::abs(cross) / Math::hypot(along.x(), along.y()));
    }
    return nearest;
}

TEST(DoomMapWallPickerTest, ThePickedWallIsTheNearestSurfaceOfE1M1)
{
    long t;
    long i;
    long s;
    long rays = 0;
    long walls = 0;
    long wrong = 0;

    // Arrange
    const String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement* in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( in == NULL ) {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }
    String problem;
    WadDirectory directory;
    DoomMap map;
    ASSERT_TRUE(WadArchivePersistence::importDirectory(*in, &directory, &problem));
    const long index = directory.findLump("E1M1");
    ASSERT_TRUE(DoomMapPersistence::importMap(*in, directory, index, DoomSkyBackground("F_SKY1", "SKY1"), &map,
                                              &problem));
    ArrayList<DoomMapThing> things;
    ASSERT_TRUE(DoomMapPersistence::importMapThings(*in, directory, index, &things, &problem));
    DoomMapMedia* images = DoomMapMediaPersistence::importMedia(*in, directory, map, &problem);
    in->close();
    delete in;
    ASSERT_TRUE(images != NULL);
    const DoomMapSurfaces surfaces(map, *images);
    DoomMapWallPicker picker(map, *images);

    // Action: rays from the eyes of a player at some things, in all directions
    for ( t = 0; t < things.size(); t += 8 ) {
        const Vector2Di place = things.get(t).getPosition();
        const DoomSector& sector = map.getSectors().get(map.getLeafSector(map.leafAt(place)));
        const Vector3Dd eyes(place.x(), place.y(), sector.getFloorHeight() + 41);
        for ( i = 0; i < 100; i++ ) {
            const double yaw = 0.0137 + i * 2.39996;
            const double pitch = -0.6 + 0.0121 * i;
            const Ray ray(eyes, Vector3Dd(Math::cos(yaw) * Math::cos(pitch), Math::sin(yaw) * Math::cos(pitch),
                                          Math::sin(pitch)));
            double nearest = Double::MAX_VALUE;
            BOOLEAN isWall = FALSE;
            for ( s = 0; s < surfaces.getSurfaceCount(); s++ ) {
                const double distance = distanceTo(surfaces.getSurface(s), ray);
                if ( distance < nearest ) {
                    nearest = distance;
                    isWall = !surfaces.getSurface(s).isFlat();
                }
            }
            const long picked = picker.pickAlong(ray);
            rays++;
            walls += isWall ? 1 : 0;
            // The vertices of the segs are rounded, so that the walls drawn are up to a map unit from their line
            if ( (isWall ? 1 : 0) != (picked >= 0 ? 1 : 0) ||
                 (isWall &&
                  distanceToSide(map, picked, eyes.add(ray.getDirection().multiply(nearest))) > 1.0) ) {
                wrong++;
            }
        }
    }

    // Assert
    EXPECT_TRUE(walls > 500 && rays - walls > 500);
    EXPECT_EQ(0, wrong);
    delete images;
}

TEST(DoomMapWallPickerTest, ThePickedSectorIsTheOneOfTheNearestSurfaceOfE1M1)
{
    long t;
    long i;
    long s;
    long k;
    long rays = 0;
    long wrong = 0;

    // Arrange
    const String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement* in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( in == NULL ) {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }
    String problem;
    WadDirectory directory;
    DoomMap map;
    ASSERT_TRUE(WadArchivePersistence::importDirectory(*in, &directory, &problem));
    const long index = directory.findLump("E1M1");
    ASSERT_TRUE(DoomMapPersistence::importMap(*in, directory, index, DoomSkyBackground("F_SKY1", "SKY1"), &map,
                                              &problem));
    ArrayList<DoomMapThing> things;
    ASSERT_TRUE(DoomMapPersistence::importMapThings(*in, directory, index, &things, &problem));
    DoomMapMedia* images = DoomMapMediaPersistence::importMedia(*in, directory, map, &problem);
    in->close();
    delete in;
    ASSERT_TRUE(images != NULL);
    ArrayList<DoomMapSurfaces*> sectors;
    for ( s = 0; s < map.getSectors().size(); s++ ) {
        sectors.add(new DoomMapSurfaces(DoomMapSurfaces::ofSector(map, *images, s)));
    }
    DoomMapWallPicker picker(map, *images);

    // Action: rays from the eyes of a player at some things, in all directions
    for ( t = 0; t < things.size(); t += 8 ) {
        const Vector2Di place = things.get(t).getPosition();
        const DoomSector& sector = map.getSectors().get(map.getLeafSector(map.leafAt(place)));
        const Vector3Dd eyes(place.x(), place.y(), sector.getFloorHeight() + 41);
        for ( i = 0; i < 100; i++ ) {
            const double yaw = 0.0137 + i * 2.39996;
            const double pitch = -0.6 + 0.0121 * i;
            const Ray ray(eyes, Vector3Dd(Math::cos(yaw) * Math::cos(pitch), Math::sin(yaw) * Math::cos(pitch),
                                          Math::sin(pitch)));
            // The nearest surface of each sector, the nearest sector, and the nearest one of the others
            double nearest = Double::MAX_VALUE;
            double second = Double::MAX_VALUE;
            long expected = DoomMapWallPicker::NONE;
            for ( s = 0; s < sectors.size(); s++ ) {
                double ofSector = Double::MAX_VALUE;
                for ( k = 0; k < sectors.get(s)->getSurfaceCount(); k++ ) {
                    ofSector = Math::min(ofSector, distanceTo(sectors.get(s)->getSurface(k), ray));
                }
                if ( ofSector < nearest ) {
                    second = nearest;
                    nearest = ofSector;
                    expected = s;
                }
                else {
                    second = Math::min(second, ofSector);
                }
            }
            rays++;
            // Where two sectors meet, both are as near: the rounding of the segs may give either one
            if ( second - nearest > 1.0 && picker.pickSectorAlong(ray) != expected ) {
                wrong++;
            }
        }
    }

    // Assert
    EXPECT_TRUE(rays > 1000);
    EXPECT_EQ(0, wrong);
    for ( s = 0; s < sectors.size(); s++ ) {
        delete sectors.get(s);
    }
    delete images;
}

VITRAL_TEST_MAIN()
