import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { TriangleMesh } from "../../../environment/geometry/surface/TriangleMesh.js";

export class ReaderPlyResult {
    /// OWN: part of this object; released with it
    private triangleMesh: TriangleMesh | null = null;
    private pointCloud = new ArrayList<Vector3Dd>();

    /// BORROW (return): attribute of this object, or null; valid while it lives or until detached
    public getTriangleMesh(): TriangleMesh | null {
        return this.triangleMesh;
    }

    /// OWN: `value`: ownership passes to this object; released with it unless detached; may be null
    public setTriangleMesh(value: TriangleMesh | null): void {
        this.triangleMesh = value;
    }

    public getPointCloud(): ArrayList<Vector3Dd> {
        return this.pointCloud;
    }

    public setPointCloud(value: ArrayList<Vector3Dd>): void {
        this.pointCloud = value;
    }
}
