package vsdk.toolkit.io.geometry.ply;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;

public class ReaderPlyResult {
    /// OWN: part of this object; released with it.
    private TriangleMesh triangleMesh;
    private ArrayList<Vector3Dd> pointCloud;

    public ReaderPlyResult() {
        triangleMesh = null;
        pointCloud = new ArrayList<Vector3Dd>();
    }

    /// BORROW (return): attribute of this object, or null; valid while it lives or until detached.
    public TriangleMesh getTriangleMesh() {
        return triangleMesh;
    }

    /// OWN: `value`: ownership passes to this object; released with it unless detached; may be
    /// null.
    public void setTriangleMesh(TriangleMesh value) {
        triangleMesh = value;
    }

    public ArrayList<Vector3Dd> getPointCloud() {
        return pointCloud;
    }

    public void setPointCloud(ArrayList<Vector3Dd> value) {
        pointCloud = value;
    }
}
