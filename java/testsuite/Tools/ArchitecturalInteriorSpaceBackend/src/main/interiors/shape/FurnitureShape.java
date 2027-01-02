package interiors.shape;

import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.stream.IntStream;

import interiors.catalog.Block;
import interiors.catalog.FurnitureKind;
import interiors.catalog.FurniturePlace;
import interiors.catalog.FurnitureSlot;
import interiors.model.Furniture;
import interiors.planar.Point;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkin;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkinGridPatchBuilder;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkinPatch;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSurfaceClaim;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
The surfaces of a piece of furniture: one solid for each of its blocks, with its own skin. They are made once for each
kind and sizes. What nobody can see is left out: what is against the floor, the wall of the piece or another block.
*/
public final class FurnitureShape
{
    private static final double TOLERANCE = 1.0e-5;
    /** From a surface to the points where another block is looked for */
    private static final double HAIR = 1.0e-3;
    private static final int LARGEST_CACHE = 256;

    private static final Map<Key, List<Face>> KNOWN = new LinkedHashMap<>(16, 0.75f, true)
    {
        @Override
        protected boolean removeEldestEntry(Map.Entry<Key, List<Face>> eldest)
        {
            return size() > LARGEST_CACHE;
        }
    };

    /**
    @param slot name of the surface
    @param corners three or four, counterclockwise from the air
    */
    public record Face(String slot, List<Vector3Dd> corners)
    {
    }

    private record Key(String kind, Map<String, Double> sizes, PatchSizes patches)
    {
    }

    private FurnitureShape()
    {
    }

    /** @return the faces of a piece where it is */
    public static List<Face> listFaces(Furniture furniture, PatchSizes patches)
    {
        FurnitureKind kind = furniture.findKind().orElseThrow();
        Key key = new Key(kind.id(), kind.sizesOf(furniture.parameters()), patches);
        List<Face> faces;
        synchronized ( KNOWN ) {
            faces = KNOWN.computeIfAbsent(key, unused -> makeFaces(kind, furniture, patches));
        }
        double base = furniture.position().z();
        return faces.stream().map(face -> new Face(face.slot(), face.corners().stream().map(corner -> {
            Point place = furniture.placed(new Point(corner.x(), corner.y()));
            return new Vector3Dd(place.x(), place.y(), base + corner.z());
        }).toList())).toList();
    }

    private static List<Face> makeFaces(FurnitureKind kind, Furniture furniture, PatchSizes patches)
    {
        List<Block> blocks = kind.listBlocks(furniture.parameters());
        List<String> slots = kind.slots().stream().map(FurnitureSlot::name).toList();
        List<Face> faces = new ArrayList<>();
        for ( Block block : blocks ) {
            for ( SolidSkinPatch patch : listPatches(block, slots, patches) ) {
                List<Vector3Dd> corners = patch.getCorners().stream()
                    .map(corner -> axesOf(block, corner)).toList();
                if ( !isHidden(kind, blocks, block, corners, axesOf(block, patch.getNormal())) ) {
                    faces.add(new Face(slots.get(patch.getSlot()), corners));
                }
            }
        }
        return List.copyOf(faces);
    }

    /** @return the patches of a block that goes up; `axesOf` lays down the others */
    private static List<SolidSkinPatch> listPatches(Block block, List<String> slots, PatchSizes patches)
    {
        List<Point> profile = block.profile();
        int ends = slots.indexOf(block.ends());
        int sides = slots.indexOf(block.sides());
        PolyhedralBoundedSolid solid = new Prism(profile, block.from(), block.to()).toSolid();
        ArrayList<SolidSurfaceClaim> claims = new ArrayList<>();
        claims.add(new SolidSurfaceClaim(Outlines.flat(profile, block.to()), ends, 0));
        claims.add(new SolidSurfaceClaim(Outlines.flat(Outlines.reversed(profile), block.from()), ends, 0));
        IntStream.range(0, profile.size()).forEach(i -> claims.add(new SolidSurfaceClaim(
            Outlines.upright(profile.get(i), profile.get((i + 1) % profile.size()), block.from(), block.to()),
            sides, 0)));
        return new SolidSkinGridPatchBuilder(patches.largestSize(), patches.largestProportion(),
            patches.smallestSize()).build(new SolidSkin(solid, claims, TOLERANCE));
    }

    /** @return a vector of a block that was made upwards, in the axes of the piece */
    private static Vector3Dd axesOf(Block block, Vector3Dd vector)
    {
        return block.isUp() ? vector : new Vector3Dd(vector.z(), vector.x(), vector.y());
    }

    private static boolean isHidden(
        FurnitureKind kind, List<Block> blocks, Block own, List<Vector3Dd> corners, Vector3Dd normal)
    {
        boolean isOnFloor = kind.place() == FurniturePlace.FLOOR && normal.z() < -1.0 + TOLERANCE &&
            corners.stream().allMatch(corner -> corner.z() < TOLERANCE);
        boolean isOnWall = kind.place() == FurniturePlace.WALL && normal.y() > 1.0 - TOLERANCE &&
            corners.stream().allMatch(corner -> corner.y() > -TOLERANCE);
        if ( isOnFloor || isOnWall ) {
            return true;
        }
        Vector3Dd center = new Vector3Dd(0.0, 0.0, 0.0);
        for ( Vector3Dd corner : corners ) {
            center = center.add(corner.multiply(1.0 / corners.size()));
        }
        Vector3Dd middle = center.add(normal.multiply(HAIR));
        // A convex block with all the corners has the whole face
        return blocks.stream().filter(block -> block != own).anyMatch(block -> corners.stream()
            .map(corner -> corner.add(normal.multiply(HAIR)))
            .map(corner -> corner.add(middle.subtract(corner).multiply(HAIR)))
            .allMatch(corner -> block.contains(corner.x(), corner.y(), corner.z())));
    }
}
