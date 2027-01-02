import { Double } from "../../../../../../../java/lang/Double.js";
import { Float } from "../../../../../../../java/lang/Float.js";
import { Math as JavaMath } from "../../../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { SolidSkin } from "./SolidSkin.js";
import type { SolidSkinFace } from "./SolidSkinFace.js";
import type { SolidSkinPatch } from "./SolidSkinPatch.js";
import type { SolidSkinRegion } from "./SolidSkinRegion.js";
import { _PlanarContours } from "./_PlanarContours.js";

/**
Checks a skin and its patches. It compares each patch with the others of its
face, so it is for tests and for what is saved, and not for each edit.
*/
export class SolidSkinValidator {
    private constructor() {}

    /**
    @param isMatched whether the corners of the patches of one region must meet
    @return one line for each problem, with its place; empty when there is none
    */
    /// BORROW: `skinRef`, `patches`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static validate(
        skinRef: SolidSkin,
        patches: ArrayList<SolidSkinPatch>,
        isMatched: boolean,
    ): ArrayList<string> {
        const problems = new ArrayList<string>();
        for (let i = 0; i < skinRef.getFaces().size(); i++) {
            /// BORROW: element of the faces of `skinRef`; valid in this method.
            const faceRef = skinRef.getFaces().get(i);
            SolidSkinValidator.checkRegions(faceRef, skinRef.getTolerance(), problems);
            for (let j = 0; j < faceRef.getRegions().size(); j++) {
                const pieces = new ArrayList<ArrayList<Vector2Dd>>();
                for (let k = 0; k < patches.size(); k++) {
                    if (patches.get(k).getFace() === i && patches.get(k).getRegion() === j) {
                        pieces.add(
                            SolidSkinValidator.checkPatch(patches.get(k), faceRef, skinRef.getTolerance(), problems),
                        );
                    }
                }
                SolidSkinValidator.checkPieces(faceRef, j, pieces, isMatched, skinRef.getTolerance(), problems);
            }
        }
        return problems;
    }

    /// BORROW: `faceRef`, `problems`: valid during the call.
    private static checkRegions(faceRef: SolidSkinFace, tolerance: number, problems: ArrayList<string>): void {
        let area = 0.0;
        for (let i = 0; i < faceRef.getRegions().size(); i++) {
            /// BORROW: element of the regions of `faceRef`; valid in this method.
            const regionRef = faceRef.getRegions().get(i);
            area += regionRef.getArea();
            if (regionRef.getSlot() === SolidSkin.UNCLAIMED) {
                SolidSkinValidator.addProblem(
                    problems,
                    faceRef,
                    regionRef.getContours().get(0).get(0),
                    "nothing claims " + Double.toString(regionRef.getArea()) + " m2",
                );
            }
            for (let j = 0; j < i; j++) {
                const common = new ArrayList<ArrayList<Vector2Dd>>();
                _PlanarContours.divide(
                    faceRef.getRegions().get(j).getContours(),
                    regionRef.getContours(),
                    tolerance,
                    common,
                    new ArrayList<ArrayList<Vector2Dd>>(),
                );
                if (!common.isEmpty()) {
                    SolidSkinValidator.addProblem(
                        problems,
                        faceRef,
                        common.get(0).get(0),
                        "two regions have the same place",
                    );
                }
            }
        }
        SolidSkinValidator.checkArea(faceRef, faceRef.getContours(), area, tolerance, "the regions", problems);
    }

    /**
    @return the corners in the coordinates of the face
    */
    /// BORROW: `patchRef`, `faceRef`, `problems`: valid during the call.
    private static checkPatch(
        patchRef: SolidSkinPatch,
        faceRef: SolidSkinFace,
        tolerance: number,
        problems: ArrayList<string>,
    ): ArrayList<Vector2Dd> {
        const corners = new ArrayList<Vector2Dd>();
        let center = new Vector2Dd();
        for (let i = 0; i < patchRef.getCorners().size(); i++) {
            const corner = patchRef.getCorners().get(i);
            corners.add(faceRef.getPlane().project(corner));
            center = center.add(corners.get(i));
            if (JavaMath.abs(faceRef.getPlane().signedDistance(corner)) > tolerance) {
                SolidSkinValidator.addProblem(problems, faceRef, corners.get(i), "a patch is out of the plane");
            }
        }
        center = center.multiply(1.0 / corners.size());
        /// BORROW: element of the regions of `faceRef`; valid in this method.
        const regionRef = faceRef.getRegions().get(patchRef.getRegion());
        if (patchRef.getSlot() !== regionRef.getSlot()) {
            SolidSkinValidator.addProblem(problems, faceRef, center, "a patch has not the slot of its region");
        }
        for (let i = 0; i < corners.size(); i++) {
            const corner = corners.get(i);
            const side = _PlanarContours.next(corners, i).subtract(corner);
            const before = corner.subtract(_PlanarContours.previous(corners, i));
            if (
                side.length() <= tolerance ||
                (_PlanarContours.cross(before, side) <= 0.0 && corners.size() <= 4) ||
                _PlanarContours.cross(before, side) < -tolerance * (before.length() + side.length())
            ) {
                SolidSkinValidator.addProblem(problems, faceRef, corner, "a patch is not convex, or is clockwise");
            }
            SolidSkinValidator.checkInside(faceRef, regionRef, corner, tolerance, problems);
            SolidSkinValidator.checkInside(faceRef, regionRef, corner.add(side.multiply(0.5)), tolerance, problems);
        }
        SolidSkinValidator.checkInside(faceRef, regionRef, center, tolerance, problems);
        return corners;
    }

    /// BORROW: `faceRef`, `regionRef`, `problems`: valid during the call.
    private static checkInside(
        faceRef: SolidSkinFace,
        regionRef: SolidSkinRegion,
        point: Vector2Dd,
        tolerance: number,
        problems: ArrayList<string>,
    ): void {
        if (
            !_PlanarContours.contains(regionRef.getContours(), point) &&
            !_PlanarContours.isInBorder(regionRef.getContours(), point, tolerance)
        ) {
            SolidSkinValidator.addProblem(problems, faceRef, point, "a patch goes out of its region");
        }
    }

    /// BORROW: `faceRef`, `pieces`, `problems`: valid during the call.
    private static checkPieces(
        faceRef: SolidSkinFace,
        region: number,
        pieces: ArrayList<ArrayList<Vector2Dd>>,
        isMatched: boolean,
        tolerance: number,
        problems: ArrayList<string>,
    ): void {
        const bounds = new ArrayList<number[]>();
        for (let i = 0; i < pieces.size(); i++) {
            const piece = new ArrayList<ArrayList<Vector2Dd>>();
            piece.add(pieces.get(i));
            bounds.add(_PlanarContours.boundsOf(piece));
        }
        for (let i = 0; i < pieces.size(); i++) {
            for (let j = 0; j < pieces.size(); j++) {
                if (_PlanarContours.areApart(bounds.get(i), bounds.get(j), tolerance)) {
                    continue;
                }
                if (
                    j < i &&
                    !SolidSkinValidator.hasSeparatingSide(pieces.get(i), pieces.get(j), tolerance) &&
                    !SolidSkinValidator.hasSeparatingSide(pieces.get(j), pieces.get(i), tolerance)
                ) {
                    SolidSkinValidator.addProblem(
                        problems,
                        faceRef,
                        pieces.get(i).get(0),
                        "two patches have the same place",
                    );
                }
                if (isMatched && i !== j) {
                    SolidSkinValidator.checkMatch(faceRef, pieces.get(i), pieces.get(j), tolerance, problems);
                }
            }
        }
        SolidSkinValidator.checkArea(
            faceRef,
            faceRef.getRegions().get(region).getContours(),
            _PlanarContours.areaOf(pieces),
            tolerance,
            "the patches",
            problems,
        );
    }

    /// BORROW: `first`, `second`: valid during the call.
    private static hasSeparatingSide(
        first: ArrayList<Vector2Dd>,
        second: ArrayList<Vector2Dd>,
        tolerance: number,
    ): boolean {
        for (let i = 0; i < first.size(); i++) {
            const direction = _PlanarContours.direction(first.get(i), _PlanarContours.next(first, i));
            let isOut = true;
            for (let j = 0; j < second.size() && isOut; j++) {
                isOut = _PlanarContours.cross(direction, second.get(j).subtract(first.get(i))) <= tolerance;
            }
            if (isOut) {
                return true;
            }
        }
        return false;
    }

    /// BORROW: `faceRef`, `first`, `second`, `problems`: valid during the call.
    private static checkMatch(
        faceRef: SolidSkinFace,
        first: ArrayList<Vector2Dd>,
        second: ArrayList<Vector2Dd>,
        tolerance: number,
        problems: ArrayList<string>,
    ): void {
        for (let i = 0; i < first.size(); i++) {
            for (let j = 0; j < second.size(); j++) {
                const start = second.get(j);
                const end = _PlanarContours.next(second, j);
                if (
                    _PlanarContours.distanceToSegment(first.get(i), start, end) <= tolerance &&
                    Vector2Dd.distance(first.get(i), start) > 2.0 * tolerance &&
                    Vector2Dd.distance(first.get(i), end) > 2.0 * tolerance
                ) {
                    SolidSkinValidator.addProblem(
                        problems,
                        faceRef,
                        first.get(i),
                        "a corner is in the middle of a side",
                    );
                }
            }
        }
    }

    /// BORROW: `faceRef`, `contours`, `problems`: valid during the call.
    private static checkArea(
        faceRef: SolidSkinFace,
        contours: ArrayList<ArrayList<Vector2Dd>>,
        area: number,
        tolerance: number,
        parts: string,
        problems: ArrayList<string>,
    ): void {
        let perimeter = 0.0;
        for (let i = 0; i < contours.size(); i++) {
            for (let j = 0; j < contours.get(i).size(); j++) {
                perimeter += Vector2Dd.distance(contours.get(i).get(j), _PlanarContours.next(contours.get(i), j));
            }
        }
        const expected = _PlanarContours.areaOf(contours);
        if (JavaMath.abs(area - expected) > tolerance * perimeter) {
            SolidSkinValidator.addProblem(
                problems,
                faceRef,
                contours.get(0).get(0),
                parts + " have " + Double.toString(area) + " m2, and not " + Double.toString(expected),
            );
        }
    }

    /// BORROW: `problems`, `faceRef`: valid during the call.
    private static addProblem(
        problems: ArrayList<string>,
        faceRef: SolidSkinFace,
        place: Vector2Dd,
        text: string,
    ): void {
        const point = faceRef.getPlane().unproject(place);
        problems.add(
            "Face " +
                faceRef.getId() +
                ", at (" +
                Float.toString(point.x()) +
                ", " +
                Float.toString(point.y()) +
                ", " +
                Float.toString(point.z()) +
                "): " +
                text,
        );
    }
}
