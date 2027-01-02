package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Checks a skin and its patches. It compares each patch with the others of its
face, so it is for tests and for what is saved, and not for each edit.
*/
public final class SolidSkinValidator
{
    private SolidSkinValidator()
    {
    }

    /**
    @param isMatched whether the corners of the patches of one region must meet
    @return one line for each problem, with its place; empty when there is none
    */
    /// BORROW: `skinRef`, `patches`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static ArrayList<String> validate(
        SolidSkin skinRef, ArrayList<SolidSkinPatch> patches, boolean isMatched)
    {
        ArrayList<String> problems = new ArrayList<String>();
        for ( int i = 0; i < skinRef.getFaces().size(); i++ ) {
            /// BORROW: element of the faces of `skinRef`; valid in this method.
            SolidSkinFace faceRef = skinRef.getFaces().get(i);
            checkRegions(faceRef, skinRef.getTolerance(), problems);
            for ( int j = 0; j < faceRef.getRegions().size(); j++ ) {
                ArrayList<ArrayList<Vector2Dd>> pieces = new ArrayList<ArrayList<Vector2Dd>>();
                for ( int k = 0; k < patches.size(); k++ ) {
                    if ( patches.get(k).getFace() == i && patches.get(k).getRegion() == j ) {
                        pieces.add(checkPatch(
                            patches.get(k), faceRef, skinRef.getTolerance(), problems));
                    }
                }
                checkPieces(faceRef, j, pieces, isMatched, skinRef.getTolerance(), problems);
            }
        }
        return problems;
    }

    /// BORROW: `faceRef`, `problems`: valid during the call.
    private static void checkRegions(SolidSkinFace faceRef, double tolerance, ArrayList<String> problems)
    {
        double area = 0.0;
        for ( int i = 0; i < faceRef.getRegions().size(); i++ ) {
            /// BORROW: element of the regions of `faceRef`; valid in this method.
            SolidSkinRegion regionRef = faceRef.getRegions().get(i);
            area += regionRef.getArea();
            if ( regionRef.getSlot() == SolidSkin.UNCLAIMED ) {
                addProblem(problems, faceRef, regionRef.getContours().get(0).get(0),
                    "nothing claims " + regionRef.getArea() + " m2");
            }
            for ( int j = 0; j < i; j++ ) {
                ArrayList<ArrayList<Vector2Dd>> common = new ArrayList<ArrayList<Vector2Dd>>();
                _PlanarContours.divide(faceRef.getRegions().get(j).getContours(), regionRef.getContours(),
                    tolerance, common, new ArrayList<ArrayList<Vector2Dd>>());
                if ( !common.isEmpty() ) {
                    addProblem(problems, faceRef, common.get(0).get(0), "two regions have the same place");
                }
            }
        }
        checkArea(faceRef, faceRef.getContours(), area, tolerance, "the regions", problems);
    }

    /**
    @return the corners in the coordinates of the face
    */
    /// BORROW: `patchRef`, `faceRef`, `problems`: valid during the call.
    private static ArrayList<Vector2Dd> checkPatch(SolidSkinPatch patchRef, SolidSkinFace faceRef,
        double tolerance, ArrayList<String> problems)
    {
        ArrayList<Vector2Dd> corners = new ArrayList<Vector2Dd>();
        Vector2Dd center = new Vector2Dd();
        for ( int i = 0; i < patchRef.getCorners().size(); i++ ) {
            Vector3Dd corner = patchRef.getCorners().get(i);
            corners.add(faceRef.getPlane().project(corner));
            center = center.add(corners.get(i));
            if ( Math.abs(faceRef.getPlane().signedDistance(corner)) > tolerance ) {
                addProblem(problems, faceRef, corners.get(i), "a patch is out of the plane");
            }
        }
        center = center.multiply(1.0 / corners.size());
        /// BORROW: element of the regions of `faceRef`; valid in this method.
        SolidSkinRegion regionRef = faceRef.getRegions().get(patchRef.getRegion());
        if ( patchRef.getSlot() != regionRef.getSlot() ) {
            addProblem(problems, faceRef, center, "a patch has not the slot of its region");
        }
        for ( int i = 0; i < corners.size(); i++ ) {
            Vector2Dd corner = corners.get(i);
            Vector2Dd side = _PlanarContours.next(corners, i).subtract(corner);
            Vector2Dd before = corner.subtract(_PlanarContours.previous(corners, i));
            if ( side.length() <= tolerance ||
                 _PlanarContours.cross(before, side) <= 0.0 && corners.size() <= 4 ||
                 _PlanarContours.cross(before, side) < -tolerance * (before.length() + side.length()) ) {
                addProblem(problems, faceRef, corner, "a patch is not convex, or is clockwise");
            }
            checkInside(faceRef, regionRef, corner, tolerance, problems);
            checkInside(faceRef, regionRef, corner.add(side.multiply(0.5)), tolerance, problems);
        }
        checkInside(faceRef, regionRef, center, tolerance, problems);
        return corners;
    }

    /// BORROW: `faceRef`, `regionRef`, `problems`: valid during the call.
    private static void checkInside(SolidSkinFace faceRef, SolidSkinRegion regionRef, Vector2Dd point,
        double tolerance, ArrayList<String> problems)
    {
        if ( !_PlanarContours.contains(regionRef.getContours(), point) &&
             !_PlanarContours.isInBorder(regionRef.getContours(), point, tolerance) ) {
            addProblem(problems, faceRef, point, "a patch goes out of its region");
        }
    }

    /// BORROW: `faceRef`, `pieces`, `problems`: valid during the call.
    private static void checkPieces(SolidSkinFace faceRef, int region, ArrayList<ArrayList<Vector2Dd>> pieces,
        boolean isMatched, double tolerance, ArrayList<String> problems)
    {
        ArrayList<double[]> bounds = new ArrayList<double[]>();
        for ( int i = 0; i < pieces.size(); i++ ) {
            ArrayList<ArrayList<Vector2Dd>> piece = new ArrayList<ArrayList<Vector2Dd>>();
            piece.add(pieces.get(i));
            bounds.add(_PlanarContours.boundsOf(piece));
        }
        for ( int i = 0; i < pieces.size(); i++ ) {
            for ( int j = 0; j < pieces.size(); j++ ) {
                if ( _PlanarContours.areApart(bounds.get(i), bounds.get(j), tolerance) ) {
                    continue;
                }
                if ( j < i && !hasSeparatingSide(pieces.get(i), pieces.get(j), tolerance) &&
                     !hasSeparatingSide(pieces.get(j), pieces.get(i), tolerance) ) {
                    addProblem(problems, faceRef, pieces.get(i).get(0), "two patches have the same place");
                }
                if ( isMatched && i != j ) {
                    checkMatch(faceRef, pieces.get(i), pieces.get(j), tolerance, problems);
                }
            }
        }
        checkArea(faceRef, faceRef.getRegions().get(region).getContours(), _PlanarContours.areaOf(pieces),
            tolerance, "the patches", problems);
    }

    /// BORROW: `first`, `second`: valid during the call.
    private static boolean hasSeparatingSide(
        ArrayList<Vector2Dd> first, ArrayList<Vector2Dd> second, double tolerance)
    {
        for ( int i = 0; i < first.size(); i++ ) {
            Vector2Dd direction = _PlanarContours.direction(first.get(i), _PlanarContours.next(first, i));
            boolean isOut = true;
            for ( int j = 0; j < second.size() && isOut; j++ ) {
                isOut = _PlanarContours.cross(direction, second.get(j).subtract(first.get(i))) <= tolerance;
            }
            if ( isOut ) {
                return true;
            }
        }
        return false;
    }

    /// BORROW: `faceRef`, `first`, `second`, `problems`: valid during the call.
    private static void checkMatch(SolidSkinFace faceRef, ArrayList<Vector2Dd> first,
        ArrayList<Vector2Dd> second, double tolerance, ArrayList<String> problems)
    {
        for ( int i = 0; i < first.size(); i++ ) {
            for ( int j = 0; j < second.size(); j++ ) {
                Vector2Dd start = second.get(j);
                Vector2Dd end = _PlanarContours.next(second, j);
                if ( _PlanarContours.distanceToSegment(first.get(i), start, end) <= tolerance &&
                     Vector2Dd.distance(first.get(i), start) > 2.0 * tolerance &&
                     Vector2Dd.distance(first.get(i), end) > 2.0 * tolerance ) {
                    addProblem(problems, faceRef, first.get(i), "a corner is in the middle of a side");
                }
            }
        }
    }

    /// BORROW: `faceRef`, `contours`, `problems`: valid during the call.
    private static void checkArea(SolidSkinFace faceRef, ArrayList<ArrayList<Vector2Dd>> contours, double area,
        double tolerance, String parts, ArrayList<String> problems)
    {
        double perimeter = 0.0;
        for ( int i = 0; i < contours.size(); i++ ) {
            for ( int j = 0; j < contours.get(i).size(); j++ ) {
                perimeter += Vector2Dd.distance(
                    contours.get(i).get(j), _PlanarContours.next(contours.get(i), j));
            }
        }
        double expected = _PlanarContours.areaOf(contours);
        if ( Math.abs(area - expected) > tolerance * perimeter ) {
            addProblem(problems, faceRef, contours.get(0).get(0),
                parts + " have " + area + " m2, and not " + expected);
        }
    }

    /// BORROW: `problems`, `faceRef`: valid during the call.
    private static void addProblem(
        ArrayList<String> problems, SolidSkinFace faceRef, Vector2Dd place, String text)
    {
        Vector3Dd point = faceRef.getPlane().unproject(place);
        problems.add("Face " + faceRef.getId() + ", at (" + (float)point.x() + ", " + (float)point.y() + ", " +
            (float)point.z() + "): " + text);
    }
}
