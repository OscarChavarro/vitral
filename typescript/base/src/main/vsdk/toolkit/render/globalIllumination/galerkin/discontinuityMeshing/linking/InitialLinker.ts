import type { CubatureRule } from "../../../../../numericalAnalysis/cubatureRules/CubatureRule.js";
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
    public static linkReceiver(
        receiver: PatchMesh,
        meshes: readonly PatchMesh[],
        receiverRule: CubatureRule,
        sourceRule: CubatureRule,
        classifier: VisibilityClassifier,
        visibilityQuery: GalerkinVisibilityQuery,
        scratch: WorkerScratch,
        epsilon: number,
    ): void {
        for (let s = 0; s < meshes.length; s++) {
            const source = meshes[s]!;
            if (source === receiver || !receiver.getFace().facing(source.getFace())) {
                continue;
            }
            for (let i = 0; i < receiver.getNumberOfRoots(); i++) {
                for (let j = 0; j < source.getNumberOfRoots(); j++) {
                    const link = TriangleFormFactor.createLink(
                        receiver.getRoot(i),
                        source.getRoot(j),
                        receiverRule,
                        sourceRule,
                        classifier,
                        visibilityQuery,
                        scratch,
                        epsilon,
                    );
                    if (link !== null) {
                        receiver.getRoot(i).addLink(link);
                    }
                }
            }
        }
    }
}
