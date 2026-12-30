package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.statistics.RenderRayStatistics;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureRule;

/**
Scratch of the area to area form factor computation. Very often the source or
receiver element is the same as in the previous computation, so the cubature
rules, nodes and kernel values of the last element pair are kept here and
reused.

Workspace: mutable, owned by the solver (the serial one) or by a parallel
Jacobi worker, and passed explicitly to FormFactorStrategy.
It also tells where the shadow rays are counted (the global statistics, or the
counters of a worker, added to them afterwards) and whether the "nodes too
close" warnings are reported at once or kept, as element pairs, for a later
report in the serial order.

Java adaptation: the distance cells that the C++ port keeps on the stack live
here too, so the computation does not allocate them.
*/
public class FormFactorWorkspace {
    // Capacity of the per-node arrays: the largest number of nodes of a
    // cubature rule the solver may use (GalerkinState checks its rules)
    public static final int MAXIMUM_CUBATURE_NODES = 20;

    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the
    /// solver.
    private GalerkinElement lastReceiverRef;
    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the
    /// solver.
    private GalerkinElement lastSourceRef;
    /// BORROW: cubature rule of the state; outlives this workspace.
    private CubatureRule receiverCubatureRuleRef;
    /// BORROW: cubature rule of the state; outlives this workspace.
    private CubatureRule sourceCubatureRuleRef;
    private final Vector3Dd[] receiverNodes = new Vector3Dd[FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
    private final Vector3Dd[] sourceNodes = new Vector3Dd[FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
    private final double[][] kernel = new double[FormFactorWorkspace.MAXIMUM_CUBATURE_NODES][FormFactorWorkspace.MAXIMUM_CUBATURE_NODES];
    private double maximumKernelValue;
    private int visibilityCount; // Number of rays that "pass" occluders
    /// BORROW: counters of the state or of a worker; must outlive this workspace.
    private final RenderRayStatistics shadowStatisticsRef; // Not owned
    /// BORROW: list in the record of the worker, or null to report at once.
    private ArrayList<GalerkinElement> deferredNodesTooCloseRef; // Not owned; null to report at once

    private final double[] kernelDistance = new double[1];
    private final double[] shadowTestDistance = new double[1];

    /// BORROW: `inShadowStatisticsRef`: kept in attribute `shadowStatisticsRef` (see its owner).
    public FormFactorWorkspace(RenderRayStatistics inShadowStatisticsRef) {
        shadowStatisticsRef = inShadowStatisticsRef;
        deferredNodesTooCloseRef = null;
        for ( int i = 0; i < FormFactorWorkspace.MAXIMUM_CUBATURE_NODES; i++ ) {
            receiverNodes[i] = new Vector3Dd();
            sourceNodes[i] = new Vector3Dd();
        }
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree
    /// by the solver.
    public GalerkinElement getLastReceiver() {
        return lastReceiverRef;
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree
    /// by the solver.
    public GalerkinElement getLastSource() {
        return lastSourceRef;
    }

    /// ARENA: `receiverRef`, `sourceRef`: element of the `GalerkinElementTable` of the state;
    /// released with its tree by the solver.
    public void setLastPair(GalerkinElement receiverRef, GalerkinElement sourceRef) {
        lastReceiverRef = receiverRef;
        lastSourceRef = sourceRef;
    }

    /// BORROW (return): attribute `receiverCubatureRuleRef`.
    public CubatureRule getReceiverCubatureRule() {
        return receiverCubatureRuleRef;
    }

    /// BORROW (return): attribute `sourceCubatureRuleRef`.
    public CubatureRule getSourceCubatureRule() {
        return sourceCubatureRuleRef;
    }

    /// BORROW: `ruleRef`: kept in attribute `receiverCubatureRuleRef` (see its owner).
    public void setReceiverCubatureRule(CubatureRule ruleRef) {
        receiverCubatureRuleRef = ruleRef;
    }

    /// BORROW: `ruleRef`: kept in attribute `sourceCubatureRuleRef` (see its owner).
    public void setSourceCubatureRule(CubatureRule ruleRef) {
        sourceCubatureRuleRef = ruleRef;
    }

    /// BORROW (return): attribute `receiverNodes`.
    public Vector3Dd[] getReceiverNodes() {
        return receiverNodes;
    }

    /// BORROW (return): attribute `sourceNodes`.
    public Vector3Dd[] getSourceNodes() {
        return sourceNodes;
    }

    public double[][] getKernel() {
        return kernel;
    }

    public double getMaximumKernelValue() {
        return maximumKernelValue;
    }

    public void setMaximumKernelValue(double value) {
        maximumKernelValue = value;
    }

    public int getVisibilityCount() {
        return visibilityCount;
    }

    public void setVisibilityCount(int value) {
        visibilityCount = value;
    }

    public double[] getKernelDistance() {
        return kernelDistance;
    }

    public double[] getShadowTestDistance() {
        return shadowTestDistance;
    }

    /// BORROW (return): attribute `shadowStatisticsRef`.
    public RenderRayStatistics getShadowStatistics() {
        return shadowStatisticsRef;
    }

    /**
    @param pairsRef list receiving (receiver, source) pairs, or null to report the warning at once
    */
    /// BORROW: `pairsRef`: kept in attribute `deferredNodesTooCloseRef` (see its owner).
    public void setDeferredNodesTooClose(ArrayList<GalerkinElement> pairsRef) {
        deferredNodesTooCloseRef = pairsRef;
    }

    /**
    @return true when the warning was kept for a later report, false when it is to be reported now
    */
    /// ARENA: `receiverRef`, `sourceRef`: element of the `GalerkinElementTable` of the state;
    /// released with its tree by the solver.
    public boolean deferNodesTooClose(GalerkinElement receiverRef, GalerkinElement sourceRef) {
        if ( deferredNodesTooCloseRef == null ) {
            return false;
        }
        deferredNodesTooCloseRef.add(receiverRef);
        deferredNodesTooCloseRef.add(sourceRef);
        return true;
    }
}
