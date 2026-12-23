import { Vector3Dd } from "../../../../common/linealAlgebra/Vector3Dd.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import type { ScratchVisibilityBuffer } from "../hierarchicalModel/ScratchVisibilityWorkspace.js";
import { ClusterLeafOperation } from "./ClusterLeafOperation.js";

export class ScratchRenderer implements ClusterLeafOperation {
    private readonly eyePoint: Vector3Dd;
    private readonly target: ScratchVisibilityBuffer;
    // TypeScript: the vertices of the element drawn, reused from one call to the next
    private readonly v: Vector3Dd[];

    public constructor(inEyePoint: Vector3Dd, inTarget: ScratchVisibilityBuffer) {
        this.eyePoint = inEyePoint;
        this.target = inTarget;
        this.v = new Array<Vector3Dd>(4);
    }

    public apply(galerkinElement: GalerkinElement, _galerkinState: GalerkinState, epsilon: number): void {
        const face = galerkinElement.getFace();

        // Backface culling test: only render the element if it is turned towards
        // the current eye point
        if (face.getNormal().dotProduct(this.eyePoint) + face.getPlaneConstant() < epsilon) {
            return;
        }

        for (let i = 0; i < face.getNumberOfVertices(); i++) {
            this.v[i] = face.getPosition(i);
        }

        this.target.drawPolygon(face.getNumberOfVertices(), this.v, galerkinElement);
    }
}
