package vsdk.toolkit.io.geometry.ply;

import java.util.ArrayList;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;

public class ReaderPlyResult {
    private TriangleMesh triangleMesh;
    private ArrayList<Vector3Dd> pointCloud;

    public ReaderPlyResult() {
        triangleMesh = null;
        pointCloud = new ArrayList<Vector3Dd>();
    }

    public TriangleMesh getTriangleMesh() {
        return triangleMesh;
    }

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
