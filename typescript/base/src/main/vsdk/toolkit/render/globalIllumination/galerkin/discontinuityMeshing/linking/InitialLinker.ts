import type { CubatureRule } from "../../../../../mathCore/numericalAnalysis/cubatureRules/CubatureRule.js";
import type { GalerkinVisibilityQuery } from "../../shaftCulling/GalerkinVisibilityQuery.js";
import type { PatchMesh } from "../hierarchy/PatchMesh.js";
import type { WorkerScratch } from "../solver/WorkerScratch.js";
import { TriangleFormFactor } from "../transport/TriangleFormFactor.js";
import type { VisibilityClassifier } from "../transport/VisibilityClassifier.js";

/**
The initial links of the global pass: between every root element of a
receiver patch and every root element of the patches that face it, in patch
order, stored with the receiver. Links with a zero form factor are not
kept. Stateless.
*/
export class InitialLinker {
    private constructor() {}

    /** Links the roots of the receiver mesh with the roots of every mesh facing it */
    /// BORROW: `receiverRef`, `meshesRef`, `visibilityQueryRef`, `scratchRef`: valid during the call
    public static linkReceiver(
        receiverRef: PatchMesh,
        meshesRef: readonly PatchMesh[],
        receiverRule: CubatureRule,
        sourceRule: CubatureRule,
        classifier: VisibilityClassifier,
        visibilityQueryRef: GalerkinVisibilityQuery,
        scratchRef: WorkerScratch,
        epsilon: number,
    ): void {
        for (let s = 0; s < meshesRef.length; s++) {
            /// BORROW: element of `meshesRef`; valid in this function
            const sourceRef = meshesRef[s]!;
            if (sourceRef === receiverRef || !receiverRef.getFace().facing(sourceRef.getFace())) {
                continue;
            }
            for (let i = 0; i < receiverRef.getNumberOfRoots(); i++) {
                for (let j = 0; j < sourceRef.getNumberOfRoots(); j++) {
                    /// OWN: handed to `TriangleElement.addLink`
                    const link = TriangleFormFactor.createLink(
                        receiverRef.getRoot(i),
                        sourceRef.getRoot(j),
                        receiverRule,
                        sourceRule,
                        classifier,
                        visibilityQueryRef,
                        scratchRef,
                        epsilon,
                    );
                    if (link !== null) {
                        receiverRef.getRoot(i).addLink(link);
                    }
                }
            }
        }
    }
}
