import { Logger } from "../../../../common/logging/Logger.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { AxisAlignedBoundingBox } from "../../../../environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";

/**
A convex polygon of at most MAXIMUM_VERTICES vertices (a triangle or a
quadrilateral) in its plane, with the bounds of its vertices: one end of a
polygon-to-polygon shaft (Shaft.constructFromPolygonToPolygon).

Value: built empty, then set once by its maker (GalerkinElement.initPolygon).
*/
export class ShaftPolygon {
    private static readonly MAXIMUM_VERTICES = 4;

    private normal: Vector3Dd;
    private planeConstant: number;
    private bounds: AxisAlignedBoundingBox;
    private readonly vertex: Vector3Dd[];
    private numberOfVertices: number;

    /** A polygon without vertices, with empty bounds */
    public constructor() {
        this.normal = new Vector3Dd();
        this.planeConstant = 0.0;
        this.bounds = AxisAlignedBoundingBox.empty();
        this.vertex = [];
        for (let i = 0; i < ShaftPolygon.MAXIMUM_VERTICES; i++) {
            this.vertex.push(new Vector3Dd());
        }
        this.numberOfVertices = 0;
    }

    public static getMaximumVertices(): number {
        return ShaftPolygon.MAXIMUM_VERTICES;
    }

    public getNormal(): Vector3Dd {
        return this.normal;
    }

    public getPlaneConstant(): number {
        return this.planeConstant;
    }

    public getBounds(): AxisAlignedBoundingBox {
        return this.bounds;
    }

    public getNumberOfVertices(): number {
        return this.numberOfVertices;
    }

    public getVertex(index: number): Vector3Dd {
        return this.vertex[index]!;
    }

    /** The plane of the polygon: normal . x + planeConstant = 0 */
    public setPlane(inNormal: Vector3Dd, inPlaneConstant: number): void {
        this.normal = inNormal;
        this.planeConstant = inPlaneConstant;
    }

    /**
    The vertices of the polygon, in order (at most MAXIMUM_VERTICES); the
    bounds become the empty box expanded by each of them, in that order
    */
    /// BORROW: `inVerticesRef`: valid during the call
    public setVertices(inVerticesRef: readonly Vector3Dd[], inNumberOfVertices: number): void {
        if (inNumberOfVertices < 0 || inNumberOfVertices > ShaftPolygon.MAXIMUM_VERTICES) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "setVertices", "Too many vertices for a shaft polygon");
        }
        this.numberOfVertices = inNumberOfVertices;
        this.bounds = AxisAlignedBoundingBox.empty();
        for (let i = 0; i < this.numberOfVertices; i++) {
            this.vertex[i] = inVerticesRef[i]!;
            this.bounds = this.bounds.expandedBy(this.vertex[i]!);
        }
    }
}
