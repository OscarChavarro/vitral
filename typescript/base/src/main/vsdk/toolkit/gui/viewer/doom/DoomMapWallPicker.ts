import type { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Vector2Di } from "../../../mathCore/linealAlgebra/Vector2Di.js";
import type { Camera } from "../../../environment/camera/Camera.js";
import { CameraRaySampler } from "../../../environment/camera/CameraRaySampler.js";
import { DoomBspNode } from "../../../environment/geometry/doom/DoomBspNode.js";
import { DoomMap } from "../../../environment/geometry/doom/DoomMap.js";
import type { Ray } from "../../../environment/geometry/element/Ray.js";
import { DoomMapSurfaces } from "../../../environment/scene/doom/DoomMapSurfaces.js";
import type { DoomSurface } from "../../../environment/scene/doom/DoomSurface.js";
import type { DoomMapMedia } from "../../../media/doom/DoomMapMedia.js";

/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomMapWallPicker`.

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
export class DoomMapWallPicker {
    /** What pick gives when no wall is seen at the pixel */
    public static readonly NONE = -1;
    /** What the walk gives to go on with the next leaf */
    private static readonly NOTHING_YET = -2;
    /** The length of the rays, in map units: longer than any map */
    private static readonly REACH = 1.0e6;
    /** How far from its leaf a seg may be, in map units: the vertices where the BSP cuts the lines are rounded */
    private static readonly ROUNDING = 1.0;

    private readonly map: DoomMap;
    private readonly media: DoomMapMedia;
    /** The sector of the surface that the last walk found, or NONE */
    private sector: number;
    /** The leaf where the last walk found its surface, or NONE */
    private leaf: number;
    /** The line segment of the wall that the last walk found, or NONE */
    private lineSegment: number;

    /**
    @param inMedia the images of the map, which give the holes of its masked textures
    */
    public constructor(inMap: DoomMap, inMedia: DoomMapMedia) {
        this.map = inMap;
        this.media = inMedia;
        this.sector = DoomMapWallPicker.NONE;
        this.leaf = DoomMapWallPicker.NONE;
        this.lineSegment = DoomMapWallPicker.NONE;
    }

    /**
    The side of a line whose wall is seen at a pixel
    @param cameraRef the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the side in DoomMap.getLineSides(), or NONE when a floor, a ceiling or the sky is seen
    */
    /// BORROW: `cameraRef`: valid during the call
    public pick(cameraRef: Camera, x: number, y: number): number {
        cameraRef.updateVectors();
        return this.pickAlong(new CameraRaySampler(cameraRef).generateRay(x, y));
    }

    /**
    The side of a line whose wall is the first surface that a ray meets, or NONE
    */
    public pickAlong(ray: Ray): number {
        this.sector = DoomMapWallPicker.NONE;
        this.leaf = DoomMapWallPicker.NONE;
        this.lineSegment = DoomMapWallPicker.NONE;
        if (this.map.getLeaves().size() === 0) {
            return DoomMapWallPicker.NONE;
        }
        // A map with a single leaf has no nodes
        const root = this.map.getNodes().size() === 0 ? DoomBspNode.LEAF_FLAG : this.map.getNodes().size() - 1;
        const found = this.walk(root, ray, 0.0, DoomMapWallPicker.REACH);
        return found === DoomMapWallPicker.NOTHING_YET ? DoomMapWallPicker.NONE : found;
    }

    /**
    The sector of the surface that is seen at a pixel: the one of a floor or a ceiling, or the one in front of a wall
    @param cameraRef the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the sector in DoomMap.getSectors(), or NONE when the sky or nothing is seen
    */
    /// BORROW: `cameraRef`: valid during the call
    public pickSector(cameraRef: Camera, x: number, y: number): number {
        cameraRef.updateVectors();
        return this.pickSectorAlong(new CameraRaySampler(cameraRef).generateRay(x, y));
    }

    /**
    The sector of the first surface that a ray meets, or NONE
    */
    public pickSectorAlong(ray: Ray): number {
        this.pickAlong(ray);
        return this.sector;
    }

    /**
    The leaf of the BSP where the surface that is seen at a pixel is: the one of a floor or a ceiling, or the one in front
    of a wall
    @param cameraRef the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the leaf in DoomMap.getLeaves(), or NONE when the sky or nothing is seen
    */
    /// BORROW: `cameraRef`: valid during the call
    public pickLeaf(cameraRef: Camera, x: number, y: number): number {
        cameraRef.updateVectors();
        return this.pickLeafAlong(new CameraRaySampler(cameraRef).generateRay(x, y));
    }

    /**
    The leaf of the first surface that a ray meets, or NONE
    */
    public pickLeafAlong(ray: Ray): number {
        this.pickAlong(ray);
        return this.leaf;
    }

    /**
    The line segment whose wall is seen at a pixel
    @param cameraRef the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the line segment in DoomMap.getLineSegments(), or NONE when a floor, a ceiling or the sky is
    seen
    */
    /// BORROW: `cameraRef`: valid during the call
    public pickLineSegment(cameraRef: Camera, x: number, y: number): number {
        cameraRef.updateVectors();
        return this.pickLineSegmentAlong(new CameraRaySampler(cameraRef).generateRay(x, y));
    }

    /**
    The line segment of the wall that is the first surface that a ray meets, or NONE
    */
    public pickLineSegmentAlong(ray: Ray): number {
        this.pickAlong(ray);
        return this.lineSegment;
    }

    /**
    Looks for the first surface in a child of a node, for the part of the ray inside it
    @return the index of a side, NONE when the first surface is not a wall, or NOTHING_YET
    */
    private walk(child: number, ray: Ray, from: number, to: number): number {
        if (DoomBspNode.isLeaf(child)) {
            return this.walkLeaf(DoomBspNode.indexOf(child), ray, from, to);
        }
        const node = this.map.getNodes().get(child);
        const origin = node.getPartitionOrigin();
        const direction = node.getPartitionDirection();
        const atStart = DoomMapWallPicker.crossFrom(origin, direction, ray);
        const perUnit = DoomMapWallPicker.crossAlong(direction, ray);
        const crossing = perUnit === 0.0 ? to : -atStart / perUnit;
        const isCrossed = crossing > from && crossing < to;
        const middle = (from + (isCrossed ? crossing : to)) / 2.0;
        // The right side (0) is where the cross product is negative
        const near = atStart + middle * perUnit < 0.0 ? 0 : 1;
        if (!isCrossed) {
            return this.walk(node.getChild(near), ray, from, to);
        }
        const found = this.walk(node.getChild(near), ray, from, crossing);
        return found !== DoomMapWallPicker.NOTHING_YET ? found : this.walk(node.getChild(near ^ 1), ray, crossing, to);
    }

    private walkLeaf(leafIndex: number, ray: Ray, from: number, to: number): number {
        const leaf = this.map.getLeaves().get(leafIndex);
        let found = DoomMapWallPicker.NOTHING_YET;
        let seen = DoomMapWallPicker.NONE;
        let wall = DoomMapWallPicker.NONE;
        let nearest = this.flatAlong(leafIndex, ray, from, to);
        if (nearest <= to) {
            found = DoomMapWallPicker.NONE;
            seen = this.map.getLeafSector(leafIndex);
        }
        for (let i = 0; i < leaf.getLineSegmentCount(); i++) {
            const segIndex = leaf.getFirstLineSegment() + i;
            const seg = this.map.getLineSegments().get(segIndex);
            const start = this.map.getVertices().get(seg.getStartVertex());
            const direction = this.map.getVertices().get(seg.getEndVertex()).subtract(start);
            const perUnit = DoomMapWallPicker.crossAlong(direction, ray);
            if (perUnit === 0.0) {
                continue;
            }
            // Also from its back, as it is drawn: such walls are seen over the ceilings of the sky
            const crossing = -DoomMapWallPicker.crossFrom(start, direction, ray) / perUnit;
            if (
                crossing < 0.0 ||
                crossing < from - DoomMapWallPicker.ROUNDING ||
                crossing > to + DoomMapWallPicker.ROUNDING ||
                crossing >= nearest
            ) {
                continue;
            }
            if (this.hasWallAt(segIndex, ray.getOrigin().add(ray.getDirection().multiply(crossing)))) {
                nearest = crossing;
                found = this.map.getLines().get(seg.getLine()).getSide(seg.getSide());
                seen = this.map.getLineSegmentFrontSector(segIndex);
                wall = segIndex;
            }
        }
        if (found !== DoomMapWallPicker.NOTHING_YET) {
            this.sector = seen;
            this.leaf = leafIndex;
            this.lineSegment = wall;
        }
        return found;
    }

    /**
    Where the ray meets the floor or the ceiling of a leaf, or DoomMapWallPicker.REACH * 2 when it does not
    */
    private flatAlong(leafIndex: number, ray: Ray, from: number, to: number): number {
        const none = DoomMapWallPicker.REACH * 2.0;
        const sectorIndex = this.map.getLeafSector(leafIndex);
        const rise = ray.getDirection().z();
        if (sectorIndex === DoomMap.NO_SECTOR || rise === 0.0) {
            return none;
        }
        const sector = this.map.getSectors().get(sectorIndex);
        const flat = rise < 0.0 ? sector.getFloorFlat() : sector.getCeilingFlat();
        const height = rise < 0.0 ? sector.getFloorHeight() : sector.getCeilingHeight();
        const distance = (height - ray.getOrigin().z()) / rise;
        if (
            flat.toUpperCase() === this.map.getSkyBackground().getFlat().toUpperCase() ||
            distance < 0.0 ||
            distance < from ||
            distance > to
        ) {
            return none;
        }
        // The leaf is at the right side of all its segs
        const leaf = this.map.getLeaves().get(leafIndex);
        for (let i = 0; i < leaf.getLineSegmentCount(); i++) {
            const seg = this.map.getLineSegments().get(leaf.getFirstLineSegment() + i);
            const start = this.map.getVertices().get(seg.getStartVertex());
            const direction = this.map.getVertices().get(seg.getEndVertex()).subtract(start);
            if (
                DoomMapWallPicker.crossFrom(start, direction, ray) +
                    distance * DoomMapWallPicker.crossAlong(direction, ray) >
                0.0
            ) {
                return none;
            }
        }
        return distance;
    }

    /**
    Whether a seg has a part of a wall at a point of its plane
    */
    private hasWallAt(segIndex: number, point: Vector3Dd): boolean {
        const wall = DoomMapSurfaces.ofLineSegment(this.map, this.media, segIndex);
        for (let i = 0; i < wall.getSurfaceCount(); i++) {
            if (DoomMapWallPicker.isInside(wall.getSurface(i), point)) {
                return true;
            }
        }
        return false;
    }

    /**
    Whether a point of the plane of a wall, a rectangle that starts at its lower left corner, is inside it
    */
    private static isInside(wall: DoomSurface, point: Vector3Dd): boolean {
        const corners = wall.getVertices();
        const along = corners.get(1).subtract(corners.get(0));
        const projected = point.subtract(corners.get(0)).dotProduct(along);
        return (
            projected >= 0.0 &&
            projected <= along.dotProduct(along) &&
            point.z() >= corners.get(0).z() &&
            point.z() <= corners.get(2).z()
        );
    }

    /**
    The cross product, in the plan, of a direction and the vector to the origin of the ray: negative at its right side
    */
    private static crossFrom(start: Vector2Di, direction: Vector2Di, ray: Ray): number {
        return direction.x() * (ray.getOrigin().y() - start.y()) - direction.y() * (ray.getOrigin().x() - start.x());
    }

    /**
    What that cross product grows for each map unit along the ray
    */
    private static crossAlong(direction: Vector2Di, ray: Ray): number {
        return direction.x() * ray.getDirection().y() - direction.y() * ray.getDirection().x();
    }
}
