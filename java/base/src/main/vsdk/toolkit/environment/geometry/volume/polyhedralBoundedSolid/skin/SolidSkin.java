package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin;

import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
The division of the surface of a solid among the slots that claim it. The
solid is only shape: a face of it can have parts of several slots, as the
booleans join the faces of one plane, and its id changes with each boolean.
The skin does not change the solid nor keep it, and is made again with it.
*/
public class SolidSkin
{
    /// Slot of what no claim covers
    public static final int UNCLAIMED = -1;

    private final double tolerance;
    /// OWN: the elements belong to this object; released with it.
    private final ArrayList<SolidSkinFace> faces;

    /**
    @param tolerance two points at less than this distance are the same one
    */
    private SolidSkin(double tolerance)
    {
        this.tolerance = tolerance;
        faces = new ArrayList<SolidSkinFace>();
    }

    /**
    @param tolerance two points at less than this distance are the same one
    */
    /// BORROW: `solidRef`, `claims`: valid during the call.
    public SolidSkin(PolyhedralBoundedSolid solidRef, ArrayList<SolidSurfaceClaim> claims, double tolerance)
    {
        this(tolerance);
        ArrayList<SolidSurfaceClaim> ordered = sortByOrder(claims);
        for ( int i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            faces.add(divideFace(solidRef.getPolygonsList().get(i), ordered));
        }
    }

    /**
    @param groupOfSlot for each slot, the number of the group where it goes
    @return a skin whose slots are the groups: the regions of one group that
    touch in a face are only one
    */
    /// BORROW: `groupOfSlot`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public SolidSkin grouped(int[] groupOfSlot)
    {
        SolidSkin result = new SolidSkin(tolerance);
        for ( int i = 0; i < faces.size(); i++ ) {
            /// BORROW: element of `faces`; valid in this method.
            SolidSkinFace faceRef = faces.get(i);
            ArrayList<Integer> groups = new ArrayList<Integer>();
            ArrayList<ArrayList<ArrayList<Vector2Dd>>> unions = new ArrayList<ArrayList<ArrayList<Vector2Dd>>>();
            for ( int j = 0; j < faceRef.getRegions().size(); j++ ) {
                int slot = faceRef.getRegions().get(j).getSlot();
                int group = slot == UNCLAIMED ? UNCLAIMED : groupOfSlot[slot];
                int place = groups.indexOf(group);
                if ( place < 0 ) {
                    groups.add(group);
                    unions.add(faceRef.getRegions().get(j).getContours());
                }
                else {
                    unions.set(place, _PlanarContours.unite(
                        unions.get(place), faceRef.getRegions().get(j).getContours(), tolerance));
                }
            }
            ArrayList<SolidSkinRegion> regions = new ArrayList<SolidSkinRegion>();
            for ( int j = 0; j < groups.size(); j++ ) {
                addRegions(groups.get(j), unions.get(j), regions);
            }
            result.faces.add(new SolidSkinFace(
                faceRef.getId(), faceRef.getPlane(), faceRef.getContours(), regions));
        }
        return result;
    }

    /**
    @return in the order of the solid
    */
    /// BORROW (return): attribute `faces`.
    public ArrayList<SolidSkinFace> getFaces()
    {
        return faces;
    }

    public double getTolerance()
    {
        return tolerance;
    }

    /// Stable: with the same order, the first claim goes first
    /// BORROW: `claims`: valid during the call.
    private static ArrayList<SolidSurfaceClaim> sortByOrder(ArrayList<SolidSurfaceClaim> claims)
    {
        ArrayList<SolidSurfaceClaim> ordered = new ArrayList<SolidSurfaceClaim>(claims);
        ordered.sort((first, second) -> Integer.compare(first.getOrder(), second.getOrder()));
        return ordered;
    }

    /// BORROW: `faceRef`, `claims`: valid during the call.
    private SolidSkinFace divideFace(_PolyhedralBoundedSolidFace faceRef, ArrayList<SolidSurfaceClaim> claims)
    {
        ArrayList<ArrayList<Vector3Dd>> loops = new ArrayList<ArrayList<Vector3Dd>>();
        for ( int i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            loops.add(pointsOf(faceRef.getBoundariesList().get(i)));
        }
        SolidSkinPlane plane = new SolidSkinPlane(SolidSkinPlane.normalOfLoops(loops), loops.get(0).get(0));
        ArrayList<ArrayList<Vector2Dd>> contours = project(plane, loops);
        ArrayList<SolidSkinRegion> regions = new ArrayList<SolidSkinRegion>();

        // The parts that no claim has taken yet. Each claim divides only the ones
        // near it, which soon have few corners
        ArrayList<ArrayList<ArrayList<Vector2Dd>>> rest = new ArrayList<ArrayList<ArrayList<Vector2Dd>>>();
        rest.add(contours);
        for ( int i = 0; i < claims.size() && !rest.isEmpty(); i++ ) {
            /// BORROW: element of `claims`; valid in this method.
            SolidSurfaceClaim claimRef = claims.get(i);
            if ( plane.hasPolygon(claimRef.getContours().get(0), claimRef.getNormal(), tolerance) ) {
                rest = divideParts(rest, project(plane, claimRef.getContours()), claimRef.getSlot(), regions);
            }
        }
        for ( int i = 0; i < rest.size(); i++ ) {
            regions.add(new SolidSkinRegion(UNCLAIMED, rest.get(i)));
        }
        return new SolidSkinFace(faceRef.getId(), plane, contours, regions);
    }

    /**
    @param regions receives what is in the window
    @return what is out of it
    */
    /// BORROW: `parts`, `window`, `regions`: valid during the call.
    private ArrayList<ArrayList<ArrayList<Vector2Dd>>> divideParts(
        ArrayList<ArrayList<ArrayList<Vector2Dd>>> parts, ArrayList<ArrayList<Vector2Dd>> window, int slot,
        ArrayList<SolidSkinRegion> regions)
    {
        ArrayList<ArrayList<ArrayList<Vector2Dd>>> rest = new ArrayList<ArrayList<ArrayList<Vector2Dd>>>();
        double[] bounds = _PlanarContours.boundsOf(window);
        for ( int i = 0; i < parts.size(); i++ ) {
            if ( _PlanarContours.areApart(bounds, _PlanarContours.boundsOf(parts.get(i)), -tolerance) ) {
                rest.add(parts.get(i));
                continue;
            }
            ArrayList<ArrayList<Vector2Dd>> inner = new ArrayList<ArrayList<Vector2Dd>>();
            ArrayList<ArrayList<Vector2Dd>> outer = new ArrayList<ArrayList<Vector2Dd>>();
            _PlanarContours.divide(window, parts.get(i), tolerance, inner, outer);
            addRegions(slot, inner, regions);
            rest.addAll(_PlanarContours.separate(outer, tolerance));
        }
        return rest;
    }

    /// BORROW: `contours`, `regions`: valid during the call.
    private void addRegions(int slot, ArrayList<ArrayList<Vector2Dd>> contours, ArrayList<SolidSkinRegion> regions)
    {
        ArrayList<ArrayList<ArrayList<Vector2Dd>>> parts = _PlanarContours.separate(contours, tolerance);
        for ( int i = 0; i < parts.size(); i++ ) {
            regions.add(new SolidSkinRegion(slot, parts.get(i)));
        }
    }

    /// BORROW: `loopRef`: valid during the call.
    private static ArrayList<Vector3Dd> pointsOf(_PolyhedralBoundedSolidLoop loopRef)
    {
        ArrayList<Vector3Dd> points = new ArrayList<Vector3Dd>();
        for ( int i = 0; i < loopRef.getHalfEdgesList().size(); i++ ) {
            points.add(loopRef.getHalfEdgesList().get(i).getStartingVertex().getPosition());
        }
        return points;
    }

    /// BORROW: `plane`, `loops`: valid during the call.
    private static ArrayList<ArrayList<Vector2Dd>> project(
        SolidSkinPlane plane, ArrayList<ArrayList<Vector3Dd>> loops)
    {
        ArrayList<ArrayList<Vector2Dd>> contours = new ArrayList<ArrayList<Vector2Dd>>();
        for ( int i = 0; i < loops.size(); i++ ) {
            ArrayList<Vector2Dd> contour = new ArrayList<Vector2Dd>();
            for ( int j = 0; j < loops.get(i).size(); j++ ) {
                contour.add(plane.project(loops.get(i).get(j)));
            }
            contours.add(contour);
        }
        return contours;
    }
}
