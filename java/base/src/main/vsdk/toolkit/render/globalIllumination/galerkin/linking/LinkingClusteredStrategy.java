package vsdk.toolkit.render.globalIllumination.galerkin.linking;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.memoryManagement.MemoryPool;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinBasis;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinRole;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.Interaction;

/**
Creates an initial link between the given element and the top cluster
*/
public class LinkingClusteredStrategy {
    private static final int K_SIZE = GalerkinBasis.MAX_BASIS_SIZE * GalerkinBasis.MAX_BASIS_SIZE;
    private static final MemoryPool<double[]> scalarPool = new MemoryPool<>(() -> new double[1]);
    private static final MemoryPool<double[]> matrixPool = new MemoryPool<>(() -> new double[K_SIZE]);
    private static boolean poolsInitialized = false;

    private static void ensurePoolsInitialized() {
        if (!poolsInitialized) {
            scalarPool.init(1024);
            matrixPool.init(2L * 1024L * 1024L);
            poolsInitialized = true;
        }
    }

    /// BORROW: `elementRef`, `galerkinStateRef`: valid during the call.
    public static void createInitialLinks(
        GalerkinElement elementRef,
        GalerkinRole role,
        GalerkinState galerkinStateRef)
    {
        /// BORROW: parameter `elementRef`, result of `GalerkinState.getTopCluster`; valid in this
        /// method.
        GalerkinElement receiverElementRef = null;
        /// BORROW: parameter `elementRef`, result of `GalerkinState.getTopCluster`; valid in this
        /// method.
        GalerkinElement sourceElementRef = null;

        switch ( role ) {
            case RECEIVER:
                receiverElementRef = elementRef;
                sourceElementRef = galerkinStateRef.getTopCluster();
                break;
            case SOURCE:
                sourceElementRef = elementRef;
                receiverElementRef = galerkinStateRef.getTopCluster();
                break;
            default:
                Logger.reportMessage(null, Logger.FATAL_ERROR, "createInitialLinkWithTopCluster", "Invalid role");
        }

        if ( receiverElementRef == null || sourceElementRef == null ) {
            return;
        }

        ensurePoolsInitialized();
        // Assume no light transport (overlapping receiver and source)
        int n = receiverElementRef.getBasisSize() * sourceElementRef.getBasisSize();
        /// OWN: array used only in this method; released at its end.
        double[] K;
        boolean kFromPool = false;
        if ( n == 1 ) {
            K = scalarPool.allocate(1);
            if (K == null) {
                if (scalarPool.expand(1024)) {
                    K = scalarPool.allocate(1);
                }
            }
            if (K != null) {
                kFromPool = true;
            }
            else {
                K = new double[1];
            }
            K[0] = 0.0;
        } else {
            K = matrixPool.allocate(K_SIZE);
            if (K == null) {
                if (matrixPool.expand(K_SIZE * 128)) {
                    K = matrixPool.allocate(K_SIZE);
                }
            }
            if (K != null) {
                kFromPool = true;
            }
            else {
                K = new double[K_SIZE];
            }
            for ( int i = 0; i < n; i++ ) {
                K[i] = 0.0;
            }
        }
        /// BORROW: result of `Interaction.create`; valid in this method.
        Interaction newLinkRef = Interaction.create(
            galerkinStateRef,
            receiverElementRef,
            sourceElementRef,
            K,
            Double.MAX_VALUE, // Huge value error on the form factor
            (byte)receiverElementRef.getBasisSize(),
            (byte)sourceElementRef.getBasisSize(),
            (byte)1,
            (byte)128
        );

        if ( kFromPool ) {
            if ( receiverElementRef.getBasisSize() * sourceElementRef.getBasisSize() == 1 ) {
                scalarPool.free(1);
            }
            else {
                matrixPool.free(K_SIZE);
            }
        }

        // Store interactions with the source patch for the progressive radiosity method
        // and with the receiving patch for gathering methods
        if ( galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.SOUTH_WELL ) {
            sourceElementRef.addInteraction(newLinkRef);
        } else {
            receiverElementRef.addInteraction(newLinkRef);
        }
    }
}
