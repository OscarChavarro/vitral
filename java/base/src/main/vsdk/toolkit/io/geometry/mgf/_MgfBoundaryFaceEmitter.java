package vsdk.toolkit.io.geometry.mgf;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;

/**
Turns the faces of a VITRAL boundary representation, built in the local
frame of a primitive, into MGF faces: for each face, its vertices are
defined (`v`, `p` and, if any, `n` entities, with the values written as the
MGF tessellators always did) and a `f` entity references them. So the faces
go through the same path as the faces of the file: the current transform,
the current material and its sidedness (two sided materials get twin
patches), and the grouping of the primitive in one surface.
Every face gets its own vertices, as with the classic tessellation, where
each `v` entity redefined in it gave a new vertex.
The local frame is given by an origin and three orthonormal axes u, v, w
(right handed), all in MGF coordinates: the local point (x, y, z) is
origin + x * u + y * v + z * w. A reversed emitter turns the surfaces
inside out (MGF primitives with negative radii): it reverses the order of
the vertices of the faces and the vertex normals.
*/
public final class _MgfBoundaryFaceEmitter {
    // Vertices of a primitive's face, a prism's base included
    public static final int MAXIMUM_FACE_VERTICES = 1022;
    private final Vector3Dd origin;
    private final Vector3Dd u;
    private final Vector3Dd v;
    private final Vector3Dd w;
    private final boolean reversed;

    public _MgfBoundaryFaceEmitter(Vector3Dd origin, Vector3Dd u, Vector3Dd v, Vector3Dd w, boolean reversed)
    {
        this.origin = origin;
        this.u = u;
        this.v = v;
        this.w = w;
        this.reversed = reversed;
    }

    public Vector3Dd toMgfPoint(Vector3Dd localPoint)
    {
        return new Vector3Dd(
            origin.x() + localPoint.x() * u.x() + localPoint.y() * v.x() + localPoint.z() * w.x(),
            origin.y() + localPoint.x() * u.y() + localPoint.y() * v.y() + localPoint.z() * w.y(),
            origin.z() + localPoint.x() * u.z() + localPoint.y() * v.z() + localPoint.z() * w.z());
    }

    public Vector3Dd toMgfDirection(Vector3Dd localDirection)
    {
        return new Vector3Dd(
            localDirection.x() * u.x() + localDirection.y() * v.x() + localDirection.z() * w.x(),
            localDirection.x() * u.y() + localDirection.y() * v.y() + localDirection.z() * w.y(),
            localDirection.x() * u.z() + localDirection.y() * v.z() + localDirection.z() * w.z());
    }

    /**
    Emits a face.
    @param numberOfVertices number of vertices of the face
    @param localPointsRef its vertices in the local frame, counterclockwise seen
    from the outside of the (not reversed) surface
    @param mgfNormalsRef vertex normals in MGF coordinates (oriented as the not
    reversed surface; a null vector for none), or null for no normals
    @return the MGF error code
    */
    /// BORROW: `localPointsRef`, `mgfNormalsRef`, `stateRef`: valid during the call.
    public int emitFace(int numberOfVertices, Vector3Dd[] localPointsRef, Vector3Dd[] mgfNormalsRef, _MgfReaderState stateRef)
    {
        if ( numberOfVertices < 3 || numberOfVertices > MAXIMUM_FACE_VERTICES ) {
            return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
        }
        // Entities "v _bvI =", "p x y z", "n x y z" and "f _bv0 _bv1 ..."
        ArrayList<String> vertexEntity = new ArrayList<String>();
        vertexEntity.add(_MgfEntity.name(_MgfEntity.VERTEX));
        vertexEntity.add("");
        vertexEntity.add("=");
        ArrayList<String> pointEntity = new ArrayList<String>();
        pointEntity.add(_MgfEntity.name(_MgfEntity.MGF_POINT));
        ArrayList<String> normalEntity = new ArrayList<String>();
        normalEntity.add(_MgfEntity.name(_MgfEntity.MGF_NORMAL));
        for ( int i = 0; i < 3; i++ ) {
            pointEntity.add("");
            normalEntity.add("");
        }
        ArrayList<String> faceEntity = new ArrayList<String>(numberOfVertices + 1);
        faceEntity.add(_MgfEntity.name(_MgfEntity.FACE));
        for ( int i = 0; i < numberOfVertices; i++ ) {
            // The vertices of a reversed face are taken backwards
            int k = reversed ? numberOfVertices - 1 - i : i;
            String name = "_bv" + i;
            vertexEntity.set(1, name);
            int errorCode = _MgfEntityControl.mgfHandle(vertexEntity, stateRef);
            if ( errorCode != MgfError.MGF_OK ) {
                return errorCode;
            }
            Vector3Dd point = toMgfPoint(localPointsRef[k]);
            pointEntity.set(1, _MgfTessellationMath.formatFloat(point.x()));
            pointEntity.set(2, _MgfTessellationMath.formatFloat(point.y()));
            pointEntity.set(3, _MgfTessellationMath.formatFloat(point.z()));
            errorCode = _MgfEntityControl.mgfHandle(pointEntity, stateRef);
            if ( errorCode != MgfError.MGF_OK ) {
                return errorCode;
            }
            if ( mgfNormalsRef != null && !_MgfTessellationMath.isNull(mgfNormalsRef[k], 0.0) ) {
                double sign = reversed ? -1.0 : 1.0;
                normalEntity.set(1, _MgfTessellationMath.formatFloat(sign * mgfNormalsRef[k].x()));
                normalEntity.set(2, _MgfTessellationMath.formatFloat(sign * mgfNormalsRef[k].y()));
                normalEntity.set(3, _MgfTessellationMath.formatFloat(sign * mgfNormalsRef[k].z()));
                errorCode = _MgfEntityControl.mgfHandle(normalEntity, stateRef);
                if ( errorCode != MgfError.MGF_OK ) {
                    return errorCode;
                }
            }
            faceEntity.add(name);
        }
        return _MgfEntityControl.mgfHandle(faceEntity, stateRef);
    }

    /**
    Collects the vertices of the outer loop of face number `faceIndex` of
    `solidRef` (in the list of faces), in their order.
    @return the number of vertices (at most `maximumVertices`), or -1 if the
    face has holes or more vertices
    */
    /// BORROW: `solidRef`, `localPointsRef`: valid during the call.
    public static int faceVertices(PolyhedralBoundedSolid solidRef, int faceIndex, Vector3Dd[] localPointsRef, int maximumVertices)
    {
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(faceIndex);
        if ( faceRef.getBoundariesList().size() != 1 ) {
            return -1;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this
        /// method.
        _PolyhedralBoundedSolidHalfEdge startRef = faceRef.getBoundariesList().get(0).getBoundaryStartHalfEdge();
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this
        /// method.
        _PolyhedralBoundedSolidHalfEdge heRef = startRef;
        int count = 0;
        do {
            if ( count >= maximumVertices ) {
                return -1;
            }
            localPointsRef[count++] = heRef.getStartingVertex().getPosition();
            heRef = heRef.next();
        } while ( heRef != startRef );
        return count;
    }

    /**
    @return the normal (Newell's method, not normalized) of a polygon
    */
    /// BORROW: `pointsRef`: valid during the call.
    public static Vector3Dd polygonNormal(int numberOfVertices, Vector3Dd[] pointsRef)
    {
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;
        for ( int i = 0; i < numberOfVertices; i++ ) {
            Vector3Dd a = pointsRef[i];
            Vector3Dd b = pointsRef[(i + 1) % numberOfVertices];
            x += (a.y() - b.y()) * (a.z() + b.z());
            y += (a.z() - b.z()) * (a.x() + b.x());
            z += (a.x() - b.x()) * (a.y() + b.y());
        }
        return new Vector3Dd(x, y, z);
    }

    /**
    @return the area of the faces of `solidRef` that emitSolid emits with
    `model` (in the units of the solid: the frame of the emitter does not
    change areas)
    */
    /// BORROW: `solidRef`: valid during the call.
    public static double emittedArea(PolyhedralBoundedSolid solidRef, _MgfSurfaceNormalModel model, double epsilon)
    {
        Vector3Dd[] points = new Vector3Dd[MAXIMUM_FACE_VERTICES];
        double area = 0.0;
        for ( int i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            int numberOfVertices = faceVertices(solidRef, i, points, MAXIMUM_FACE_VERTICES);
            if ( numberOfVertices < 3 ) {
                continue;
            }
            Vector3Dd centroid = new Vector3Dd(0.0, 0.0, 0.0);
            for ( int k = 0; k < numberOfVertices; k++ ) {
                centroid = centroid.add(points[k]);
            }
            centroid = centroid.multiply(1.0 / numberOfVertices);
            Vector3Dd normal = polygonNormal(numberOfVertices, points);
            if ( model.selectsFace(centroid, normal, epsilon) ) {
                // Newell's normal is twice the area
                area += 0.5 * normal.length();
            }
        }
        return area;
    }

    /**
    Emits the faces of `solidRef` selected by `model`, with the vertex normals
    it gives.
    @return the MGF error code
    */
    /// BORROW: `solidRef`, `stateRef`: valid during the call.
    public int emitSolid(PolyhedralBoundedSolid solidRef, _MgfSurfaceNormalModel model, _MgfReaderState stateRef, double epsilon)
    {
        Vector3Dd[] points = new Vector3Dd[MAXIMUM_FACE_VERTICES];
        Vector3Dd[] normals = new Vector3Dd[MAXIMUM_FACE_VERTICES];
        for ( int i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            int numberOfVertices = faceVertices(solidRef, i, points, MAXIMUM_FACE_VERTICES);
            if ( numberOfVertices < 3 ) {
                return MgfError.MGF_ERROR_ILLEGAL_ARGUMENT_VALUE;
            }
            Vector3Dd centroid = new Vector3Dd(0.0, 0.0, 0.0);
            for ( int k = 0; k < numberOfVertices; k++ ) {
                centroid = centroid.add(points[k]);
            }
            centroid = centroid.multiply(1.0 / numberOfVertices);
            if ( !model.selectsFace(centroid, polygonNormal(numberOfVertices, points), epsilon) ) {
                continue;
            }
            /// BORROW: array `normals`; valid in this method.
            Vector3Dd[] faceNormalsRef = null;
            if ( model.hasVertexNormals() ) {
                for ( int k = 0; k < numberOfVertices; k++ ) {
                    normals[k] = toMgfDirection(model.vertexNormal(points[k], epsilon));
                }
                faceNormalsRef = normals;
            }
            int errorCode = emitFace(numberOfVertices, points, faceNormalsRef, stateRef);
            if ( errorCode != MgfError.MGF_OK ) {
                return errorCode;
            }
        }
        return MgfError.MGF_OK;
    }
}
