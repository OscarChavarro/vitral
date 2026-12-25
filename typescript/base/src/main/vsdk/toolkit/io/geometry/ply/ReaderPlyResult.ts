import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
import type { TriangleMesh } from "../../../environment/geometry/surface/TriangleMesh.js";

export class ReaderPlyResult {
    private triangleMesh: TriangleMesh | null = null;
    private pointCloud = new ArrayList<Vector3Dd>();

    public getTriangleMesh(): TriangleMesh | null {
        return this.triangleMesh;
    }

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
