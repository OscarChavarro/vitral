package vsdk.toolkit.gui.viewer.doom;

// Java classes
import java.util.ArrayList;

// VSDK classes
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeaf;
import vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfaces;
import vsdk.toolkit.environment.scene.doom.DoomSurface;
import vsdk.toolkit.media.doom.DoomMapMedia;

/**
The walls of a map of the Doom engine, to find the one that is seen at a pixel of a view of its surfaces, such as the
one of the eyes of the player.

It answers the question of visibility as the engine does (R_RenderBSPNode), for one ray instead of the columns of the
screen: it walks the BSP from its root, at each node first the side where the ray comes from and then, when the ray
crosses the partition line, the other one, so that the leaves come from the nearest to the farthest. The first surface
that the ray meets is the one that is seen, and nothing behind it is looked at. The ray meets the floor and the ceiling
of a leaf, but those of the sky, which are not drawn, and the parts of the walls as DoomMapSurfaces makes them: it goes
through the openings and through the holes of the masked textures.

The same walk gives the sector of the surface that is seen (pickSector): the one of the floor or the ceiling, or the one
in front of the seg of the wall, which is the sector whose surfaces DoomMapSurfaces.ofSector gives with that wall. It
also gives the leaf of the BSP where that surface is (pickLeaf), whose surfaces DoomMapSurfaces.ofLeaves gives, and
the line segment of the wall (pickLineSegment), whose surfaces DoomMapSurfaces.ofLineSegment gives.
*/
public class DoomMapWallPicker
{
    /// What pick gives when no wall is seen at the pixel
    public static final int NONE = -1;
    /// What the walk gives to go on with the next leaf
    private static final int NOTHING_YET = -2;
    /// The length of the rays, in map units: longer than any map
    private static final double REACH = 1.0e6;
    /// How far from its leaf a seg may be, in map units: the vertices where the BSP cuts the lines are rounded
    private static final double ROUNDING = 1.0;

    private final DoomMap map;
    private final DoomMapMedia media;
    /// The sector of the surface that the last walk found, or NONE
    private int sector;
    /// The leaf where the last walk found its surface, or NONE
    private int leaf;
    /// The line segment of the wall that the last walk found, or NONE
    private int lineSegment;

    /**
    @param inMedia the images of the map, which give the holes of its masked textures
    */
    public DoomMapWallPicker(DoomMap inMap, DoomMapMedia inMedia)
    {
        map = inMap;
        media = inMedia;
        sector = NONE;
        leaf = NONE;
        lineSegment = NONE;
    }

    /**
    The side of a line whose wall is seen at a pixel
    @param cameraRef the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the side in DoomMap.getLineSides(), or NONE when a floor, a ceiling or the sky is seen
    */
    /// BORROW: `cameraRef`: valid during the call.
    public int pick(Camera cameraRef, double x, double y)
    {
        cameraRef.updateVectors();
        return pickAlong(new CameraRaySampler(cameraRef).generateRay(x, y));
    }

    /**
    The side of a line whose wall is the first surface that a ray meets, or NONE
    */
    public int pickAlong(Ray ray)
    {
        sector = NONE;
        leaf = NONE;
        lineSegment = NONE;
        if ( map.getLeaves().size() == 0 ) {
            return NONE;
        }
        // A map with a single leaf has no nodes
        final int root = map.getNodes().size() == 0 ? DoomBspNode.LEAF_FLAG : map.getNodes().size() - 1;
        final int found = walk(root, ray, 0.0, REACH);
        return found == NOTHING_YET ? NONE : found;
    }

    /**
    The sector of the surface that is seen at a pixel: the one of a floor or a ceiling, or the one in front of a wall
    @param cameraRef the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the sector in DoomMap.getSectors(), or NONE when the sky or nothing is seen
    */
    /// BORROW: `cameraRef`: valid during the call.
    public int pickSector(Camera cameraRef, double x, double y)
    {
        cameraRef.updateVectors();
        return pickSectorAlong(new CameraRaySampler(cameraRef).generateRay(x, y));
    }

    /**
    The sector of the first surface that a ray meets, or NONE
    */
    public int pickSectorAlong(Ray ray)
    {
        pickAlong(ray);
        return sector;
    }

    /**
    The leaf of the BSP where the surface that is seen at a pixel is: the one of a floor or a ceiling, or the one in front
    of a wall
    @param cameraRef the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the leaf in DoomMap.getLeaves(), or NONE when the sky or nothing is seen
    */
    /// BORROW: `cameraRef`: valid during the call.
    public int pickLeaf(Camera cameraRef, double x, double y)
    {
        cameraRef.updateVectors();
        return pickLeafAlong(new CameraRaySampler(cameraRef).generateRay(x, y));
    }

    /**
    The leaf of the first surface that a ray meets, or NONE
    */
    public int pickLeafAlong(Ray ray)
    {
        pickAlong(ray);
        return leaf;
    }

    /**
    The line segment whose wall is seen at a pixel
    @param cameraRef the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the line segment in DoomMap.getLineSegments(), or NONE when a floor, a ceiling or the sky is
    seen
    */
    /// BORROW: `cameraRef`: valid during the call.
    public int pickLineSegment(Camera cameraRef, double x, double y)
    {
        cameraRef.updateVectors();
        return pickLineSegmentAlong(new CameraRaySampler(cameraRef).generateRay(x, y));
    }

    /**
    The line segment of the wall that is the first surface that a ray meets, or NONE
    */
    public int pickLineSegmentAlong(Ray ray)
    {
        pickAlong(ray);
        return lineSegment;
    }

    /**
    Looks for the first surface in a child of a node, for the part of the ray inside it
    @return the index of a side, NONE when the first surface is not a wall, or NOTHING_YET
    */
    private int walk(int child, Ray ray, double from, double to)
    {
        if ( DoomBspNode.isLeaf(child) ) {
            return walkLeaf(DoomBspNode.indexOf(child), ray, from, to);
        }
        final DoomBspNode node = map.getNodes().get(child);
        final Vector2Di origin = node.getPartitionOrigin();
        final Vector2Di direction = node.getPartitionDirection();
        final double atStart = crossFrom(origin, direction, ray);
        final double perUnit = crossAlong(direction, ray);
        final double crossing = perUnit == 0.0 ? to : -atStart / perUnit;
        final boolean isCrossed = crossing > from && crossing < to;
        final double middle = (from + (isCrossed ? crossing : to)) / 2.0;
        // The right side (0) is where the cross product is negative
        final int near = atStart + middle * perUnit < 0.0 ? 0 : 1;
        if ( !isCrossed ) {
            return walk(node.getChild(near), ray, from, to);
        }
        final int found = walk(node.getChild(near), ray, from, crossing);
        return found != NOTHING_YET ? found : walk(node.getChild(near ^ 1), ray, crossing, to);
    }

    private int walkLeaf(int leafIndex, Ray ray, double from, double to)
    {
        final DoomBspLeaf leaf = map.getLeaves().get(leafIndex);
        int found = NOTHING_YET;
        int seen = NONE;
        int wall = NONE;
        double nearest = flatAlong(leafIndex, ray, from, to);
        if ( nearest <= to ) {
            found = NONE;
            seen = map.getLeafSector(leafIndex);
        }
        for ( int i = 0; i < leaf.getLineSegmentCount(); i++ ) {
            final int segIndex = leaf.getFirstLineSegment() + i;
            final DoomBspLineSegment seg = map.getLineSegments().get(segIndex);
            final Vector2Di start = map.getVertices().get(seg.getStartVertex());
            final Vector2Di direction = map.getVertices().get(seg.getEndVertex()).subtract(start);
            final double perUnit = crossAlong(direction, ray);
            if ( perUnit == 0.0 ) {
                continue;
            }
            // Also from its back, as it is drawn: such walls are seen over the ceilings of the sky
            final double crossing = -crossFrom(start, direction, ray) / perUnit;
            if ( crossing < 0.0 || crossing < from - ROUNDING || crossing > to + ROUNDING || crossing >= nearest ) {
                continue;
            }
            if ( hasWallAt(segIndex, ray.getOrigin().add(ray.getDirection().multiply(crossing))) ) {
                nearest = crossing;
                found = map.getLines().get(seg.getLine()).getSide(seg.getSide());
                seen = map.getLineSegmentFrontSector(segIndex);
                wall = segIndex;
            }
        }
        if ( found != NOTHING_YET ) {
            sector = seen;
            this.leaf = leafIndex;
            lineSegment = wall;
        }
        return found;
    }

    /**
    Where the ray meets the floor or the ceiling of a leaf, or REACH * 2 when it does not
    */
    private double flatAlong(int leafIndex, Ray ray, double from, double to)
    {
        final double none = REACH * 2.0;
        final int sectorIndex = map.getLeafSector(leafIndex);
        final double rise = ray.getDirection().z();
        if ( sectorIndex == DoomMap.NO_SECTOR || rise == 0.0 ) {
            return none;
        }
        final DoomSector sector = map.getSectors().get(sectorIndex);
        final String flat = rise < 0.0 ? sector.getFloorFlat() : sector.getCeilingFlat();
        final int height = rise < 0.0 ? sector.getFloorHeight() : sector.getCeilingHeight();
        final double distance = (height - ray.getOrigin().z()) / rise;
        if ( flat.equalsIgnoreCase(map.getSkyBackground().getFlat()) || distance < 0.0 || distance < from ||
             distance > to ) {
            return none;
        }
        // The leaf is at the right side of all its segs
        final DoomBspLeaf leaf = map.getLeaves().get(leafIndex);
        for ( int i = 0; i < leaf.getLineSegmentCount(); i++ ) {
            final DoomBspLineSegment seg = map.getLineSegments().get(leaf.getFirstLineSegment() + i);
            final Vector2Di start = map.getVertices().get(seg.getStartVertex());
            final Vector2Di direction = map.getVertices().get(seg.getEndVertex()).subtract(start);
            if ( crossFrom(start, direction, ray) + distance * crossAlong(direction, ray) > 0.0 ) {
                return none;
            }
        }
        return distance;
    }

    /**
    Whether a seg has a part of a wall at a point of its plane
    */
    private boolean hasWallAt(int segIndex, Vector3Dd point)
    {
        final DoomMapSurfaces wall = DoomMapSurfaces.ofLineSegment(map, media, segIndex);
        for ( int i = 0; i < wall.getSurfaceCount(); i++ ) {
            if ( isInside(wall.getSurface(i), point) ) {
                return true;
            }
        }
        return false;
    }

    /**
    Whether a point of the plane of a wall, a rectangle that starts at its lower left corner, is inside it
    */
    private static boolean isInside(DoomSurface wall, Vector3Dd point)
    {
        final ArrayList<Vector3Dd> corners = wall.getVertices();
        final Vector3Dd along = corners.get(1).subtract(corners.get(0));
        final double projected = point.subtract(corners.get(0)).dotProduct(along);
        return projected >= 0.0 && projected <= along.dotProduct(along) && point.z() >= corners.get(0).z() &&
            point.z() <= corners.get(2).z();
    }

    /**
    The cross product, in the plan, of a direction and the vector to the origin of the ray: negative at its right side
    */
    private static double crossFrom(Vector2Di start, Vector2Di direction, Ray ray)
    {
        return direction.x() * (ray.getOrigin().y() - start.y()) - direction.y() * (ray.getOrigin().x() - start.x());
    }

    /**
    What that cross product grows for each map unit along the ray
    */
    private static double crossAlong(Vector2Di direction, Ray ray)
    {
        return direction.x() * ray.getDirection().y() - direction.y() * ray.getDirection().x();
    }
}
