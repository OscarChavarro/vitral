import { MemoryPool } from "../../../../common/memoryManagement/MemoryPool.js";
import { GalerkinBasis } from "../hierarchicalModel/GalerkinBasis.js";
import { GalerkinElement } from "../hierarchicalModel/GalerkinElement.js";
import { GalerkinIterationMethod } from "../configuration/GalerkinIterationMethod.js";
import { GalerkinRole } from "../hierarchicalModel/GalerkinRole.js";
import { GalerkinState } from "../hierarchicalModel/GalerkinState.js";
import { Interaction } from "../hierarchicalModel/Interaction.js";
import { Double } from "../../../../../../java/lang/Double.js";

export class LinkingClusteredStrategy {
    // Buffers of the form factor matrix of a link, borrowed and returned in LIFO order
    private static readonly linkingClusteredPool = new MemoryPool<number[]>(() =>
        new Array<number>(receiverMatrixSize()).fill(0.0),
    );
    private static linkingClusteredPoolInitialized = false;

    private static ensureLinkingClusteredPool(): void {
        if (LinkingClusteredStrategy.linkingClusteredPoolInitialized) {
            return;
        }
        LinkingClusteredStrategy.linkingClusteredPool.init(2048);
        LinkingClusteredStrategy.linkingClusteredPoolInitialized = true;
    }

    private static borrowBuffer(): number[] {
        LinkingClusteredStrategy.ensureLinkingClusteredPool();
        let v = LinkingClusteredStrategy.linkingClusteredPool.allocate(1);
        if (v === null) {
            // The pool has a supplier, so it always grows
            LinkingClusteredStrategy.linkingClusteredPool.expand(64);
            v = LinkingClusteredStrategy.linkingClusteredPool.allocate(1);
        }
        return v!;
    }

    private static returnBuffer(_v: number[]): void {
        LinkingClusteredStrategy.linkingClusteredPool.free(1);
    }

    public static createInitialLinks(element: GalerkinElement, role: GalerkinRole, galerkinState: GalerkinState): void {
        let receiverElement: GalerkinElement | null;
        let sourceElement: GalerkinElement | null;

        switch (role) {
            case GalerkinRole.RECEIVER:
                receiverElement = element;
                sourceElement = galerkinState.getTopCluster();
                break;
            case GalerkinRole.SOURCE:
                sourceElement = element;
                receiverElement = galerkinState.getTopCluster();
                break;
            default:
                return;
        }

        if (receiverElement === null || sourceElement === null) {
            return;
        }

        let n = receiverElement.getBasisSize() * sourceElement.getBasisSize();
        const K = LinkingClusteredStrategy.borrowBuffer();
        if (n <= 0) {
            n = 1;
        }
        for (let i = 0; i < n; i++) {
            K[i] = 0.0;
        }

        const newLink = Interaction.create(
            galerkinState,
            receiverElement,
            sourceElement,
            K,
            Double.MAX_VALUE, // Huge value error on the form factor
            receiverElement.getBasisSize(),
            sourceElement.getBasisSize(),
            1,
            128,
        );

        if (galerkinState.getGalerkinIterationMethod() === GalerkinIterationMethod.SOUTH_WELL) {
            sourceElement.addInteraction(newLink);
        } else {
            receiverElement.addInteraction(newLink);
        }

        LinkingClusteredStrategy.returnBuffer(K);
    }
}

function receiverMatrixSize(): number {
    return GalerkinBasis.MAX_BASIS_SIZE * GalerkinBasis.MAX_BASIS_SIZE;
}
