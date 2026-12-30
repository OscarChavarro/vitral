import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import type { ScratchVisibilityBuffer } from "../hierarchicalModel/ScratchVisibilityWorkspace.js";
import { ClusterLeafOperation } from "./ClusterLeafOperation.js";

export class ScratchRenderer implements ClusterLeafOperation {
    private readonly eyePoint: Vector3Dd;
    private readonly target: ScratchVisibilityBuffer;
    // TypeScript: the vertices of the element drawn, reused from one call to the next
    private readonly v: Vector3Dd[];

    /// BORROW: `inTargetRef`: kept in attribute `target`; must outlive this object
    public constructor(inEyePoint: Vector3Dd, inTargetRef: ScratchVisibilityBuffer) {
        this.eyePoint = inEyePoint;
        this.target = inTargetRef;
        this.v = new Array<Vector3Dd>(4);
    }

    /// BORROW: `galerkinElementRef`, `_galerkinStateRef`: valid during the call
    public apply(galerkinElementRef: GalerkinElement, _galerkinStateRef: GalerkinState, epsilon: number): void {
        const face = galerkinElementRef.getFace();

        // Backface culling test: only render the element if it is turned towards
        // the current eye point
        if (face.getNormal().dotProduct(this.eyePoint) + face.getPlaneConstant() < epsilon) {
            return;
        }

        for (let i = 0; i < face.getNumberOfVertices(); i++) {
            this.v[i] = face.getPosition(i);
        }

        this.target.drawPolygon(face.getNumberOfVertices(), this.v, galerkinElementRef);
    }
}
