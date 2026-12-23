package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.linking;

import java.util.ArrayList;
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureRule;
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
    public static void linkReceiver(
        PatchMesh receiver,
        ArrayList<PatchMesh> meshes,
        CubatureRule receiverRule,
        CubatureRule sourceRule,
        VisibilityClassifier classifier,
        GalerkinVisibilityQuery visibilityQuery,
        WorkerScratch scratch,
        double epsilon) {
        for ( int s = 0; s < meshes.size(); s++ ) {
            final PatchMesh source = meshes.get(s);
            if ( source == receiver || !receiver.getFace().facing(source.getFace()) ) {
                continue;
            }
            for ( int i = 0; i < receiver.getNumberOfRoots(); i++ ) {
                for ( int j = 0; j < source.getNumberOfRoots(); j++ ) {
                    final TriangleLink link = TriangleFormFactor.createLink(
                        receiver.getRoot(i),
                        source.getRoot(j),
                        receiverRule,
                        sourceRule,
                        classifier,
                        visibilityQuery,
                        scratch,
                        epsilon);
                    if ( link != null ) {
                        receiver.getRoot(i).addLink(link);
                    }
                }
            }
        }
    }
}
