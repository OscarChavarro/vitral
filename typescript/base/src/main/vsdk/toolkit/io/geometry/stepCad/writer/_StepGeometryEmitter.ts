import { _StepEntityBuffer } from "./_StepEntityBuffer.js";

const fmt = _StepEntityBuffer.fmt;

/**
Emits the low-level ISO 10303-21 geometric primitives shared by the
representation context, the face surfaces and the edge curves:
CARTESIAN_POINT, DIRECTION, VECTOR, LINE, VERTEX_POINT,
AXIS2_PLACEMENT_3D, PLANE.

This is an internal collaborator of `StepWriter`.
*/
export class _StepGeometryEmitter {
    private readonly buffer: _StepEntityBuffer;

    public constructor(buffer: _StepEntityBuffer) {
        this.buffer = buffer;
    }

    public emitCartesianPoint(x: number, y: number, z: number): number {
        const id = this.buffer.nextId();
        this.buffer.appendEntity(id, "CARTESIAN_POINT('',(" + fmt(x) + "," + fmt(y) + "," + fmt(z) + "))");
        return id;
    }

    public emitDirection(x: number, y: number, z: number): number {
        const id = this.buffer.nextId();
        this.buffer.appendEntity(id, "DIRECTION('',(" + fmt(x) + "," + fmt(y) + "," + fmt(z) + "))");
        return id;
    }

    public emitVector(directionId: number, magnitude: number): number {
        const id = this.buffer.nextId();
        this.buffer.appendEntity(id, "VECTOR('',#" + directionId + "," + fmt(magnitude) + ")");
        return id;
    }

    public emitLine(pointId: number, vectorId: number): number {
        const id = this.buffer.nextId();
        this.buffer.appendEntity(id, "LINE('',#" + pointId + ",#" + vectorId + ")");
        return id;
    }

    public emitVertexPoint(cartesianPointId: number): number {
        const id = this.buffer.nextId();
        this.buffer.appendEntity(id, "VERTEX_POINT('',#" + cartesianPointId + ")");
        return id;
    }

    public emitAxis2Placement3D(originCpId: number, zDirId: number, xDirId: number): number {
        const id = this.buffer.nextId();
        this.buffer.appendEntity(id, "AXIS2_PLACEMENT_3D('',#" + originCpId + ",#" + zDirId + ",#" + xDirId + ")");
        return id;
    }

    public emitPlane(axisPlacementId: number): number {
        const id = this.buffer.nextId();
        this.buffer.appendEntity(id, "PLANE('',#" + axisPlacementId + ")");
        return id;
    }
}
