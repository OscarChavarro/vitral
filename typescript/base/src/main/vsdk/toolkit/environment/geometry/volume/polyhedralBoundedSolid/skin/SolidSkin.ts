import { Integer } from "../../../../../../../java/lang/Integer.js";
import { JavaArray } from "../../../../../../../java/lang/JavaArray.js";
import { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import type { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { PolyhedralBoundedSolid } from "../PolyhedralBoundedSolid.js";
import type { _PolyhedralBoundedSolidFace } from "../nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidLoop } from "../nodes/_PolyhedralBoundedSolidLoop.js";
import { SolidSkinFace } from "./SolidSkinFace.js";
import { SolidSkinPlane } from "./SolidSkinPlane.js";
import { SolidSkinRegion } from "./SolidSkinRegion.js";
import type { SolidSurfaceClaim } from "./SolidSurfaceClaim.js";
import { _PlanarContours } from "./_PlanarContours.js";

/**
The division of the surface of a solid among the slots that claim it. The
solid is only shape: a face of it can have parts of several slots, as the
booleans join the faces of one plane, and its id changes with each boolean.
The skin does not change the solid nor keep it, and is made again with it.
*/
export class SolidSkin {
    /// Slot of what no claim covers
    public static readonly UNCLAIMED = -1;

    private readonly tolerance: number;
    /// OWN: the elements belong to this object; released with it.
    private readonly faces: ArrayList<SolidSkinFace>;

    /**
    @param tolerance two points at less than this distance are the same one
    @internal Java private.
    */
    public constructor(tolerance: number);
    /**
    @param tolerance two points at less than this distance are the same one
    */
    /// BORROW: `solidRef`, `claims`: valid during the call.
    public constructor(solidRef: PolyhedralBoundedSolid, claims: ArrayList<SolidSurfaceClaim>, tolerance: number);
    public constructor(
        solidRefOrTolerance: PolyhedralBoundedSolid | number,
        claims?: ArrayList<SolidSurfaceClaim>,
        tolerance?: number,
    ) {
        this.faces = new ArrayList<SolidSkinFace>();
        if (typeof solidRefOrTolerance === "number") {
            this.tolerance = solidRefOrTolerance;
            return;
        }
        this.tolerance = tolerance!;
        const ordered = SolidSkin.sortByOrder(claims!);
        for (let i = 0; i < solidRefOrTolerance.getPolygonsList().size(); i++) {
            this.faces.add(this.divideFace(solidRefOrTolerance.getPolygonsList().get(i)!, ordered));
        }
    }

    /**
    @param groupOfSlot for each slot, the number of the group where it goes
    @return a skin whose slots are the groups: the regions of one group that
    touch in a face are only one
    */
    /// BORROW: `groupOfSlot`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public grouped(groupOfSlot: number[]): SolidSkin {
        const result = new SolidSkin(this.tolerance);
        for (let i = 0; i < this.faces.size(); i++) {
            /// BORROW: element of `faces`; valid in this method.
            const faceRef = this.faces.get(i);
            const groups = new ArrayList<number>();
            const unions = new ArrayList<ArrayList<ArrayList<Vector2Dd>>>();
            for (let j = 0; j < faceRef.getRegions().size(); j++) {
                const slot = faceRef.getRegions().get(j).getSlot();
                const group = slot === SolidSkin.UNCLAIMED ? SolidSkin.UNCLAIMED : JavaArray.get(groupOfSlot, slot);
                const place = groups.indexOf(group);
                if (place < 0) {
                    groups.add(group);
                    unions.add(faceRef.getRegions().get(j).getContours());
                } else {
                    unions.set(
                        place,
                        _PlanarContours.unite(
                            unions.get(place),
                            faceRef.getRegions().get(j).getContours(),
                            this.tolerance,
                        ),
                    );
                }
            }
            const regions = new ArrayList<SolidSkinRegion>();
            for (let j = 0; j < groups.size(); j++) {
                this.addRegions(groups.get(j), unions.get(j), regions);
            }
            result.faces.add(new SolidSkinFace(faceRef.getId(), faceRef.getPlane(), faceRef.getContours(), regions));
        }
        return result;
    }

    /**
    @return in the order of the solid
    */
    /// BORROW (return): attribute `faces`.
    public getFaces(): ArrayList<SolidSkinFace> {
        return this.faces;
    }

    public getTolerance(): number {
        return this.tolerance;
    }

    /// Stable: with the same order, the first claim goes first
    /// BORROW: `claims`: valid during the call.
    private static sortByOrder(claims: ArrayList<SolidSurfaceClaim>): ArrayList<SolidSurfaceClaim> {
        const ordered = new ArrayList<SolidSurfaceClaim>(claims);
        ordered.sort({ compare: (first, second) => Integer.compare(first.getOrder(), second.getOrder()) });
        return ordered;
    }

    /// BORROW: `faceRef`, `claims`: valid during the call.
    private divideFace(faceRef: _PolyhedralBoundedSolidFace, claims: ArrayList<SolidSurfaceClaim>): SolidSkinFace {
        const loops = new ArrayList<ArrayList<Vector3Dd>>();
        for (let i = 0; i < faceRef.getBoundariesList().size(); i++) {
            loops.add(SolidSkin.pointsOf(faceRef.getBoundariesList().get(i)!));
        }
        const plane = new SolidSkinPlane(SolidSkinPlane.normalOfLoops(loops), loops.get(0).get(0));
        const contours = SolidSkin.project(plane, loops);
        const regions = new ArrayList<SolidSkinRegion>();

        // The parts that no claim has taken yet. Each claim divides only the ones
        // near it, which soon have few corners
        let rest = new ArrayList<ArrayList<ArrayList<Vector2Dd>>>();
        rest.add(contours);
        for (let i = 0; i < claims.size() && !rest.isEmpty(); i++) {
            /// BORROW: element of `claims`; valid in this method.
            const claimRef = claims.get(i);
            if (plane.hasPolygon(claimRef.getContours().get(0), claimRef.getNormal(), this.tolerance)) {
                rest = this.divideParts(
                    rest,
                    SolidSkin.project(plane, claimRef.getContours()),
                    claimRef.getSlot(),
                    regions,
                );
            }
        }
        for (let i = 0; i < rest.size(); i++) {
            regions.add(new SolidSkinRegion(SolidSkin.UNCLAIMED, rest.get(i)));
        }
        return new SolidSkinFace(faceRef.getId(), plane, contours, regions);
    }

    /**
    @param regions receives what is in the window
    @return what is out of it
    */
    /// BORROW: `parts`, `window`, `regions`: valid during the call.
    private divideParts(
        parts: ArrayList<ArrayList<ArrayList<Vector2Dd>>>,
        window: ArrayList<ArrayList<Vector2Dd>>,
        slot: number,
        regions: ArrayList<SolidSkinRegion>,
    ): ArrayList<ArrayList<ArrayList<Vector2Dd>>> {
        const rest = new ArrayList<ArrayList<ArrayList<Vector2Dd>>>();
        const bounds = _PlanarContours.boundsOf(window);
        for (let i = 0; i < parts.size(); i++) {
            if (_PlanarContours.areApart(bounds, _PlanarContours.boundsOf(parts.get(i)), -this.tolerance)) {
                rest.add(parts.get(i));
                continue;
            }
            const inner = new ArrayList<ArrayList<Vector2Dd>>();
            const outer = new ArrayList<ArrayList<Vector2Dd>>();
            _PlanarContours.divide(window, parts.get(i), this.tolerance, inner, outer);
            this.addRegions(slot, inner, regions);
            rest.addAll(_PlanarContours.separate(outer, this.tolerance));
        }
        return rest;
    }

    /// BORROW: `contours`, `regions`: valid during the call.
    private addRegions(
        slot: number,
        contours: ArrayList<ArrayList<Vector2Dd>>,
        regions: ArrayList<SolidSkinRegion>,
    ): void {
        const parts = _PlanarContours.separate(contours, this.tolerance);
        for (let i = 0; i < parts.size(); i++) {
            regions.add(new SolidSkinRegion(slot, parts.get(i)));
        }
    }

    /// BORROW: `loopRef`: valid during the call.
    private static pointsOf(loopRef: _PolyhedralBoundedSolidLoop): ArrayList<Vector3Dd> {
        const points = new ArrayList<Vector3Dd>();
        for (let i = 0; i < loopRef.getHalfEdgesList().size(); i++) {
            points.add(loopRef.getHalfEdgesList().get(i)!.getStartingVertex().getPosition());
        }
        return points;
    }

    /// BORROW: `plane`, `loops`: valid during the call.
    private static project(
        plane: SolidSkinPlane,
        loops: ArrayList<ArrayList<Vector3Dd>>,
    ): ArrayList<ArrayList<Vector2Dd>> {
        const contours = new ArrayList<ArrayList<Vector2Dd>>();
        for (let i = 0; i < loops.size(); i++) {
            const contour = new ArrayList<Vector2Dd>();
            for (let j = 0; j < loops.get(i).size(); j++) {
                contour.add(plane.project(loops.get(i).get(j)));
            }
            contours.add(contour);
        }
        return contours;
    }
}
