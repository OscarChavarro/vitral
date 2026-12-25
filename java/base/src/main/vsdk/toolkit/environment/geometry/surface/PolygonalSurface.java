package vsdk.toolkit.environment.geometry.surface;

import java.util.ArrayList;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossing;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSink;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;

/**
A surface given by parameters of its own (an elevation grid, an extrusion)
whose shape is a fixed mesh of planar polygons, generated once from them.
Ray queries and bounds are those of that mesh, reported as hits of this
surface; the surface index of a hit is the index of the polygon.

Subclasses generate the mesh and may refine the detail of a hit (i.e. a
normal per quadrilateral of the source).
*/
public class PolygonalSurface extends Surface {
    private PolygonMesh mesh;

    protected PolygonalSurface(PolygonMesh mesh)
    {
        this.mesh = mesh;
        
    }

    protected PolygonMesh getMesh()
    {
        return mesh;
    }

    /**
    Changes the detail of a hit on polygon `face` after the mesh filled it.
    The default changes nothing.
    */
    protected void refineDetail(int face, boolean normalReversed, RayHit hit)
    {
        
    }


    public int getPolygonCount()
    {
        return mesh.getFaceCount();
    }

    @Override
    public boolean doIntersectionFirstHit(Ray inRay, RayHit outHit)
    {
        RayHit local = new RayHit();
        return queryFirstHit(inRay,
            new RayCrossingQuery(VSDK.EPSILON, Double.POSITIVE_INFINITY),
            outHit != null ? outHit : local) == RayFirstHitStatus.Hit;
    }

    @Override
    public void doExtraInformation(Ray inRay, double inT, RayHit outHit)
    {
        if ( outHit != null ) {
            double[] t = {inT};
            mesh.getFaceNear(inRay, inT, t);
            queryFirstHit(inRay, new RayCrossingQuery(t[0], t[0]), outHit);
        }
    }

    @Override
    public RayCrossingSupport emitRayCrossings(Ray ray, RayCrossingQuery query, RayCrossingSink sink)
    {
        // Passes the crossings of the mesh on as crossings of the surface
        RayCrossingSink owned = event -> {
            RayCrossing relabeled = new RayCrossing(event);
            relabeled.setGeometry(this);
            sink.crossing(relabeled);
        };
        return mesh.emitRayCrossings(ray, query, owned);
    }

    @Override
    public RayFirstHitStatus queryFirstHit(Ray ray, RayCrossingQuery query, RayHit result, RayBoundary boundary)
    {
        RayBoundary inner = new RayBoundary();
        RayFirstHitStatus status = mesh.queryFirstHit(ray, query, result, inner);
        if ( boundary != null ) {
            boundary.assign(new RayBoundary());
        }
        if ( status != RayFirstHitStatus.Hit ) {
            return status;
        }
        if ( boundary != null ) {
            boundary.assign(new RayBoundary(inner.getT(), this, false, inner.getSurfaceIndex()));
        }
        if ( result != null && result.needsAnySurfaceData() ) {
            refineDetail((int)inner.getSurfaceIndex(), false, result);
        }
        return status;
    }

    @Override
    public RayFirstHitStatus querySurfaceDetail(Ray ray, RayBoundary boundary, RayHit hit)
    {
        if ( boundary.getGeometry() != this ) {
            if ( hit != null ) {
                hit.clear();
            }
            return RayFirstHitStatus.InvalidInput;
        }
        RayBoundary inner = new RayBoundary(boundary);
        inner.setGeometry(mesh);
        RayFirstHitStatus status = mesh.querySurfaceDetail(ray, inner, hit);
        if ( status == RayFirstHitStatus.Hit ) {
            refineDetail((int)boundary.getSurfaceIndex(), boundary.isNormalReversed(), hit);
        }
        return status;
    }

    @Override
    public void getBounds(GeometryBounds result)
    {
        mesh.getBounds(result);
    }

    @Override
    public double[] getMinMax()
    {
        return mesh.getMinMax();
    }

    /**
    @return the boundary representation of the mesh (see
    `PolygonMesh.exportToPolyhedralBoundedSolid`), owned by the caller, or
    nullptr
    */
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid()
    {
        return mesh.exportToPolyhedralBoundedSolid();
    }
}
