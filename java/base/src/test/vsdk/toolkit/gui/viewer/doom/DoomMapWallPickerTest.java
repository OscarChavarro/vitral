package vsdk.toolkit.gui.viewer.doom;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapThing;
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry.doom.DoomMapPersistence;
import vsdk.toolkit.io.geometry.doom.wad.DoomTestWads;
import vsdk.toolkit.io.geometry.doom.wad.WadArchivePersistence;
import vsdk.toolkit.io.geometry.doom.wad.WadDirectory;
import vsdk.toolkit.io.image.doom.DoomMapMediaPersistence;
import vsdk.toolkit.media.doom.DoomMapMedia;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfaces;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfacesTest;
import vsdk.toolkit.environment.scene.doom.DoomSurface;

/**
The tests of DoomMapWallPicker, with the rooms of DoomMapSurfacesTest, and against all the surfaces of E1M1.
*/
class DoomMapWallPickerTest
{
    private static int pick(String middle, Vector3Dd origin, Vector3Dd direction)
    {
        return new DoomMapWallPicker(DoomMapSurfacesTest.rooms(0, middle, 0, false), DoomMapSurfacesTest.media())
            .pickAlong(new Ray(origin, direction));
    }

    @Test
    void aRayMeetsThePartsOfTheWallAndGoesThroughItsOpening()
    {
        // Arrange: the wall is at x = 64, with its opening from 16 to 96
        final Vector3Dd west = new Vector3Dd(-1, 0, 0);

        // Action and assert
        expectEq(0, pick("-", new Vector3Dd(120, 64, 8), west));
        expectEq(0, pick("-", new Vector3Dd(120, 64, 110), west));
        expectEq(DoomMapWallPicker.NONE, pick("-", new Vector3Dd(120, 64, 50), west));
    }

    @Test
    void aFloorHidesTheWallBehindIt()
    {
        // Action and assert: the first ray meets the floor at x = 110, the second one the wall at the height 2
        expectEq(DoomMapWallPicker.NONE, pick("-", new Vector3Dd(120, 64, 10), new Vector3Dd(-1, 0, -1)));
        expectEq(0, pick("-", new Vector3Dd(120, 64, 58), new Vector3Dd(-1, 0, -1)));
    }

    @Test
    void aRayGoesThroughTheHolesOfAMaskedTexture()
    {
        // Arrange: the texture hangs from 96, its column 1 has only holes, and the wall starts at its column 8
        final Vector3Dd west = new Vector3Dd(-1, 0, 0);

        // Action and assert
        expectEq(0, pick("MASK", new Vector3Dd(120, 64.5, 95.5), west));
        expectEq(DoomMapWallPicker.NONE, pick("MASK", new Vector3Dd(120, 65.5, 95.5), west));
    }

    private static int pickSector(Vector3Dd origin, Vector3Dd direction)
    {
        return new DoomMapWallPicker(DoomMapSurfacesTest.rooms(0, "-", 0, false), DoomMapSurfacesTest.media())
            .pickSectorAlong(new Ray(origin, direction));
    }

    @Test
    void theSectorOfTheSurfaceSeenIsPicked()
    {
        // Action and assert: the lower part of the wall faces the right room (sector 0), the floor of the right room,
        // the ceiling of the left room (sector 1), and nothing through the opening of a map without outer walls
        expectEq(0, pickSector(new Vector3Dd(120, 64, 8), new Vector3Dd(-1, 0, 0)));
        expectEq(0, pickSector(new Vector3Dd(120, 64, 10), new Vector3Dd(-1, 0, -1)));
        expectEq(1, pickSector(new Vector3Dd(10, 64, 50), new Vector3Dd(1, 0, 1)));
        expectEq(DoomMapWallPicker.NONE, pickSector(new Vector3Dd(120, 64, 50), new Vector3Dd(-1, 0, 0)));
    }

    @Test
    void theLineSegmentOfTheWallSeenIsPicked()
    {
        // Arrange
        final DoomMapWallPicker picker =
            new DoomMapWallPicker(DoomMapSurfacesTest.rooms(0, "-", 0, false), DoomMapSurfacesTest.media());

        // Action and assert: the lower part of the wall is on the seg 0, which runs along the front side; a floor and
        // the opening have no seg
        expectEq(0, picker.pickLineSegmentAlong(new Ray(new Vector3Dd(120, 64, 8), new Vector3Dd(-1, 0, 0))));
        expectEq(DoomMapWallPicker.NONE,
            picker.pickLineSegmentAlong(new Ray(new Vector3Dd(120, 64, 10), new Vector3Dd(-1, 0, -1))));
        expectEq(DoomMapWallPicker.NONE,
            picker.pickLineSegmentAlong(new Ray(new Vector3Dd(120, 64, 50), new Vector3Dd(-1, 0, 0))));
    }

    /**
    The distance along a ray to a surface, or infinity; its polygon is convex
    */
    private static double distanceTo(DoomSurface surface, Ray ray)
    {
        final ArrayList<Vector3Dd> corners = surface.getVertices();
        final Vector3Dd first = corners.get(0);
        final Vector3Dd normal = corners.get(1).subtract(first).crossProduct(corners.get(2).subtract(first));
        final double facing = normal.dotProduct(ray.getDirection());
        final double distance =
            facing == 0.0 ? -1.0 : normal.dotProduct(first.subtract(ray.getOrigin())) / facing;
        if ( !(distance >= 0.0) ) {
            return Double.POSITIVE_INFINITY;
        }
        final Vector3Dd point = ray.getOrigin().add(ray.getDirection().multiply(distance));
        for ( int i = 0; i < corners.size(); i++ ) {
            final Vector3Dd along = corners.get((i + 1) % corners.size()).subtract(corners.get(i));
            if ( along.crossProduct(point.subtract(corners.get(i))).dotProduct(normal) < 0.0 ) {
                return Double.POSITIVE_INFINITY;
            }
        }
        return distance;
    }

    /**
    The distance in the plan from a point to the line of a side
    */
    private static double distanceToSide(DoomMap map, int lineSide, Vector3Dd point)
    {
        double nearest = Double.POSITIVE_INFINITY;
        for ( int i = 0; i < map.getLines().size(); i++ ) {
            final DoomLine line = map.getLines().get(i);
            if ( line.getSide(0) != lineSide && line.getSide(1) != lineSide ) {
                continue;
            }
            final Vector2Di start = map.getVertices().get(line.getStartVertex());
            final Vector2Di along = map.getVertices().get(line.getEndVertex()).subtract(start);
            final double cross = along.x() * (point.y() - start.y()) - along.y() * (point.x() - start.x());
            nearest = Math.min(nearest, Math.abs(cross) / Math.hypot(along.x(), along.y()));
        }
        return nearest;
    }

    @Test
    void thePickedWallIsTheNearestSurfaceOfE1M1() throws IOException
    {
        // Arrange
        if ( !new File(DoomTestWads.pathOf("doom.wad")).exists() ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }
        final FilePersistenceElement in = new FilePersistenceElement(new File(DoomTestWads.pathOf("doom.wad")));
        final DoomMap map;
        final ArrayList<DoomMapThing> things;
        final DoomMapMedia media;
        try {
            final WadDirectory directory = WadArchivePersistence.importDirectory(in);
            final int index = directory.findLump("E1M1");
            map = DoomMapPersistence.importMap(in, directory, index, new DoomSkyBackground("F_SKY1", "SKY1"));
            things = DoomMapPersistence.importMapThings(in, directory, index);
            media = DoomMapMediaPersistence.importMedia(in, directory, map);
        }
        finally {
            in.close();
        }
        final DoomMapSurfaces surfaces = new DoomMapSurfaces(map, media);
        final DoomMapWallPicker picker = new DoomMapWallPicker(map, media);
        int rays = 0;
        int walls = 0;
        int wrong = 0;

        // Action: rays from the eyes of a player at some things, in all directions
        for ( int t = 0; t < things.size(); t += 8 ) {
            final Vector2Di place = things.get(t).getPosition();
            final DoomSector sector = map.getSectors().get(map.getLeafSector(map.leafAt(place)));
            final Vector3Dd eyes = new Vector3Dd(place.x(), place.y(), sector.getFloorHeight() + 41);
            for ( int i = 0; i < 100; i++ ) {
                final double yaw = 0.0137 + i * 2.39996;
                final double pitch = -0.6 + 0.0121 * i;
                final Ray ray = new Ray(eyes, new Vector3Dd(Math.cos(yaw) * Math.cos(pitch),
                    Math.sin(yaw) * Math.cos(pitch), Math.sin(pitch)));
                double nearest = Double.POSITIVE_INFINITY;
                boolean isWall = false;
                for ( int s = 0; s < surfaces.getSurfaceCount(); s++ ) {
                    final double distance = distanceTo(surfaces.getSurface(s), ray);
                    if ( distance < nearest ) {
                        nearest = distance;
                        isWall = !surfaces.getSurface(s).isFlat();
                    }
                }
                final int picked = picker.pickAlong(ray);
                rays++;
                walls += isWall ? 1 : 0;
                // The vertices of the segs are rounded, so that the walls drawn are up to a map unit from their line
                if ( isWall != (picked >= 0) ||
                     isWall && distanceToSide(map, picked, eyes.add(ray.getDirection().multiply(nearest))) > 1.0 ) {
                    wrong++;
                }
            }
        }

        // Assert
        expectTrue(walls > 500 && rays - walls > 500);
        expectEq(0, wrong);
    }

    @Test
    void thePickedSectorIsTheOneOfTheNearestSurfaceOfE1M1() throws IOException
    {
        // Arrange
        if ( !new File(DoomTestWads.pathOf("doom.wad")).exists() ) {
            Assumptions.abort(DoomTestWads.notFound("doom.wad"));
        }
        final FilePersistenceElement in = new FilePersistenceElement(new File(DoomTestWads.pathOf("doom.wad")));
        final DoomMap map;
        final ArrayList<DoomMapThing> things;
        final DoomMapMedia media;
        try {
            final WadDirectory directory = WadArchivePersistence.importDirectory(in);
            final int index = directory.findLump("E1M1");
            map = DoomMapPersistence.importMap(in, directory, index, new DoomSkyBackground("F_SKY1", "SKY1"));
            things = DoomMapPersistence.importMapThings(in, directory, index);
            media = DoomMapMediaPersistence.importMedia(in, directory, map);
        }
        finally {
            in.close();
        }
        ArrayList<DoomMapSurfaces> sectors = new ArrayList<DoomMapSurfaces>();
        for ( int s = 0; s < map.getSectors().size(); s++ ) {
            sectors.add(DoomMapSurfaces.ofSector(map, media, s));
        }
        final DoomMapWallPicker picker = new DoomMapWallPicker(map, media);
        int rays = 0;
        int wrong = 0;

        // Action: rays from the eyes of a player at some things, in all directions
        for ( int t = 0; t < things.size(); t += 8 ) {
            final Vector2Di place = things.get(t).getPosition();
            final DoomSector sector = map.getSectors().get(map.getLeafSector(map.leafAt(place)));
            final Vector3Dd eyes = new Vector3Dd(place.x(), place.y(), sector.getFloorHeight() + 41);
            for ( int i = 0; i < 100; i++ ) {
                final double yaw = 0.0137 + i * 2.39996;
                final double pitch = -0.6 + 0.0121 * i;
                final Ray ray = new Ray(eyes, new Vector3Dd(Math.cos(yaw) * Math.cos(pitch),
                    Math.sin(yaw) * Math.cos(pitch), Math.sin(pitch)));
                // The nearest surface of each sector, the nearest sector, and the nearest one of the others
                double nearest = Double.POSITIVE_INFINITY;
                double second = Double.POSITIVE_INFINITY;
                int expected = DoomMapWallPicker.NONE;
                for ( int s = 0; s < sectors.size(); s++ ) {
                    double ofSector = Double.POSITIVE_INFINITY;
                    for ( int k = 0; k < sectors.get(s).getSurfaceCount(); k++ ) {
                        ofSector = Math.min(ofSector, distanceTo(sectors.get(s).getSurface(k), ray));
                    }
                    if ( ofSector < nearest ) {
                        second = nearest;
                        nearest = ofSector;
                        expected = s;
                    }
                    else {
                        second = Math.min(second, ofSector);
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
        expectTrue(rays > 1000);
        expectEq(0, wrong);
    }
}
