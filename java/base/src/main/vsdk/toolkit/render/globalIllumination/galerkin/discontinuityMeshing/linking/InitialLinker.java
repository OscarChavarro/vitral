package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.linking;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureRule;
import vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling.GalerkinVisibilityQuery;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.hierarchy.PatchMesh;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver.WorkerScratch;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport.TriangleFormFactor;
import vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.transport.VisibilityClassifier;

/**
The initial links of the global pass: between every root element of a
receiver patch and every root element of the patches that face it, in patch
order, stored with the receiver. Links with a zero form factor are not
kept. Stateless.
*/
public final class InitialLinker {
    private InitialLinker() {
    }

    /** Links the roots of the receiver mesh with the roots of every mesh facing it */
    /// BORROW: `receiverRef`, `meshesRef`, `visibilityQueryRef`, `scratchRef`: valid during the
    /// call.
    public static void linkReceiver(
        PatchMesh receiverRef,
        ArrayList<PatchMesh> meshesRef,
        CubatureRule receiverRule,
        CubatureRule sourceRule,
        VisibilityClassifier classifier,
        GalerkinVisibilityQuery visibilityQueryRef,
        WorkerScratch scratchRef,
        double epsilon) {
        for ( int s = 0; s < meshesRef.size(); s++ ) {
            /// BORROW: element of `meshesRef`; valid in this method.
            final PatchMesh sourceRef = meshesRef.get(s);
            if ( sourceRef == receiverRef || !receiverRef.getFace().facing(sourceRef.getFace()) ) {
                continue;
            }
            for ( int i = 0; i < receiverRef.getNumberOfRoots(); i++ ) {
                for ( int j = 0; j < sourceRef.getNumberOfRoots(); j++ ) {
                    /// OWN: handed to list `links`.
                    final TriangleLink link = TriangleFormFactor.createLink(
                        receiverRef.getRoot(i),
                        sourceRef.getRoot(j),
                        receiverRule,
                        sourceRule,
                        classifier,
                        visibilityQueryRef,
                        scratchRef,
                        epsilon);
                    if ( link != null ) {
                        receiverRef.getRoot(i).addLink(link);
                    }
                }
            }
        }
    }
}
