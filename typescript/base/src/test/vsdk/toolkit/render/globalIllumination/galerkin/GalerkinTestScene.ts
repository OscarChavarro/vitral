// Port of cpp/base/src/test/vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { AxisAlignedBoundingBox } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { PlanarFace } from "vsdk/toolkit/environment/geometry/element/PlanarFace.js";
import type { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import type { GalerkinSolver } from "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinSolver.js";
import { GalerkinFaceTable } from "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.js";
import { GalerkinGeometryNodeKind } from "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryNodeKind.js";
import { GalerkinGeometryTable } from "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinGeometryTable.js";
import { GalerkinRadiometry } from "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRadiometry.js";
import type { GalerkinRayExclusions } from "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinRayExclusions.js";
import { GalerkinVisibilityQuery } from "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityQuery.js";
import { GalerkinVisibilityWorkspace } from "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityWorkspace.js";

class Workspace extends GalerkinVisibilityWorkspace {
    public constructor() {
        super();
    }
}

class EveryFace extends GalerkinVisibilityQuery {
    public constructor(private readonly faces: GalerkinFaceTable) {
        super();
    }

    public newWorkspace(): GalerkinVisibilityWorkspace {
        return new Workspace();
    }

    public anyFrontFaceHit(
        ray: Ray,
        minimumDistance: number,
        maximumDistance: number[],
        exclusions: GalerkinRayExclusions,
        _workspace: GalerkinVisibilityWorkspace,
    ): number {
        for (let i = 0; i < this.faces.getNumberOfFaces(); i++) {
            const hit = new PlanarFace.RayHit();
            if (
                !exclusions.excludesFace(i) &&
                this.faces
                    .getFace(i)
                    .rayHit(ray.getOrigin(), ray.getDirection(), true, false, minimumDistance, maximumDistance[0]!, hit)
            ) {
                maximumDistance[0] = hit.getDistance();
                return i;
            }
        }
        return -1;
    }
}

/**
A small scene for the tests of the Galerkin solvers: planar faces of gray
diffuse materials, the geometry hierarchies over them, and a visibility query
that tests every face against every ray (no spatial index), so that what it
answers depends only on PlanarFace.rayHit
*/
export class GalerkinTestScene {
    private readonly faces = new GalerkinFaceTable();
    private readonly geometries = new GalerkinGeometryTable();
    private readonly visibility = new EveryFace(this.faces);

    /**
    Adds the parallelogram of a corner and its two edges, whose front side is
    the one of edge1 x edge2. An emittance above zero makes it a light source.
    Returns its face index
    */
    public addRectangle(
        corner: Vector3Dd,
        edge1: Vector3Dd,
        edge2: Vector3Dd,
        reflectance: number,
        emittance: number,
    ): number {
        const positions = [corner, corner.add(edge1), corner.add(edge1).add(edge2), corner.add(edge2)];
        const index = this.faces.getNumberOfFaces();
        this.faces.addFace(
            index,
            new PlanarFace(4, positions),
            new ColorRgb(reflectance, reflectance, reflectance),
            new ColorRgb(emittance, emittance, emittance),
            emittance > 0.0,
            -1,
        );
        return index;
    }

    /** A square parallel to z = 0 that faces up, of minimum corner (x, y, z) */
    public addFloor(x: number, y: number, z: number, side: number, reflectance: number, emittance: number): number {
        return this.addRectangle(
            new Vector3Dd(x, y, z),
            new Vector3Dd(side, 0, 0),
            new Vector3Dd(0, side, 0),
            reflectance,
            emittance,
        );
    }

    /** A square parallel to z = 0 that faces down, of minimum corner (x, y, z) */
    public addCeiling(x: number, y: number, z: number, side: number, reflectance: number, emittance: number): number {
        return this.addRectangle(
            new Vector3Dd(x, y, z),
            new Vector3Dd(0, side, 0),
            new Vector3Dd(side, 0, 0),
            reflectance,
            emittance,
        );
    }

    /**
    Makes the hierarchies: an aggregate of face sets of facesPerSet
    consecutive faces each, root of the clusters and of the scene
    */
    public groupFaces(facesPerSet: number): void {
        const sets: number[] = [];
        let all = AxisAlignedBoundingBox.empty();
        const count = this.faces.getNumberOfFaces();
        for (let first = 0; first < count; first += facesPerSet) {
            const last = Math.min(first + facesPerSet, count) - 1;
            let bounds = AxisAlignedBoundingBox.empty();
            const items: number[] = [];
            for (let i = first; i <= last; i++) {
                bounds = bounds.enclosing(this.faces.getBounds(i));
                items.push(i);
            }
            const node = this.geometries.addNode(GalerkinGeometryNodeKind.FACE_SET, true, bounds, first, last);
            this.geometries.setItems(node, items);
            sets.push(node);
            all = all.enclosing(bounds);
        }
        const root = this.geometries.addNode(GalerkinGeometryNodeKind.AGGREGATE, true, all, 0, count - 1);
        this.geometries.setItems(root, sets);
        this.geometries.setClusterRoot(root);
        this.geometries.addToSceneWorld(root);
    }

    /** Gives the scene to a solver */
    public bind(solver: GalerkinSolver): void {
        solver.setFaces(this.faces);
        solver.setGeometries(this.geometries);
        solver.setRadiometry(GalerkinRadiometry.fromFaces(this.faces));
        solver.setVisibility(this.visibility, null);
    }
}
