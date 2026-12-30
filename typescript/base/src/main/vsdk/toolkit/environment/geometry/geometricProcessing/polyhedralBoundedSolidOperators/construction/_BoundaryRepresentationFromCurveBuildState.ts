import { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { PolyhedralBoundedSolid } from "../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidNumericPolicy } from "../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";

export class _BoundaryRepresentationFromCurveBuildState {
    /// OWN: new solid; returned to the caller at the end of
    /// `PolyhedralBoundedSolidModeler.createBrepFromParametricCurve`
    private readonly solid = new PolyhedralBoundedSolid();
    private firstLoop = true;
    private beginningOfLoop = true;
    private nextVertexId = 1;
    private lastLoopStartVertexId = 1;
    private nextFaceId = 1;
    private firstPointInLoop = new Vector3Dd();
    private lastAcceptedPoint: Vector3Dd | null = null;
    private weldEpsilon = PolyhedralBoundedSolidNumericPolicy.BREP_BIG_EPSILON;
    private verticesInCurrentLoop = 0;

    /// BORROW (return): attribute `solid`
    public getSolid(): PolyhedralBoundedSolid {
        return this.solid;
    }

    public isFirstLoop(): boolean {
        return this.firstLoop;
    }

    public setFirstLoop(value: boolean): void {
        this.firstLoop = value;
    }

    public isBeginningOfLoop(): boolean {
        return this.beginningOfLoop;
    }

    public setBeginningOfLoop(value: boolean): void {
        this.beginningOfLoop = value;
    }

    public getNextVertexId(): number {
        return this.nextVertexId;
    }

    public setNextVertexId(value: number): void {
        this.nextVertexId = value;
    }

    public getLastLoopStartVertexId(): number {
        return this.lastLoopStartVertexId;
    }

    public setLastLoopStartVertexId(value: number): void {
        this.lastLoopStartVertexId = value;
    }

    public getNextFaceId(): number {
        return this.nextFaceId;
    }

    public setNextFaceId(value: number): void {
        this.nextFaceId = value;
    }

    public getFirstPointInLoop(): Vector3Dd {
        return this.firstPointInLoop;
    }

    public setFirstPointInLoop(value: Vector3Dd): void {
        this.firstPointInLoop = value;
    }

    public getLastAcceptedPoint(): Vector3Dd | null {
        return this.lastAcceptedPoint;
    }

    public setLastAcceptedPoint(value: Vector3Dd | null): void {
        this.lastAcceptedPoint = value;
    }

    public getWeldEpsilon(): number {
        return this.weldEpsilon;
    }

    public setWeldEpsilon(value: number): void {
        this.weldEpsilon = value;
    }

    public getVerticesInCurrentLoop(): number {
        return this.verticesInCurrentLoop;
    }

    public setVerticesInCurrentLoop(value: number): void {
        this.verticesInCurrentLoop = value;
    }
}
