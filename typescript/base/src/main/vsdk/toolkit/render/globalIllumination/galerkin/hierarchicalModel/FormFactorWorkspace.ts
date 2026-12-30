import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { RenderRayStatistics } from "../../../../mathCore/statistics/RenderRayStatistics.js";
import type { GalerkinElement } from "./GalerkinElement.js";
import type { CubatureRule } from "../../../../mathCore/numericalAnalysis/cubatureRules/CubatureRule.js";

/**
Scratch of the area to area form factor computation. Very often the source or
receiver element is the same as in the previous computation, so the cubature
rules, nodes and kernel values of the last element pair are kept here and
reused.

Workspace: mutable, owned by the solver (the serial one) or by a parallel
Jacobi worker, and passed explicitly to FormFactorStrategy.
It also tells where the shadow rays are counted (the global statistics, or the
counters of a worker, added to them afterwards).

TypeScript adaptation: the distance cells that the C++
port keeps on the stack live here too, so the computation allocates nothing.
*/
export class FormFactorWorkspace {
    // Capacity of the per-node arrays: the largest number of nodes of a
    // cubature rule the solver may use (GalerkinState checks its rules)
    public static readonly MAXIMUM_CUBATURE_NODES = 20;

    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the solver
    private lastReceiverRef: GalerkinElement | null = null;
    /// ARENA: element of the `GalerkinElementTable` of the state; released with its tree by the solver
    private lastSourceRef: GalerkinElement | null = null;
    /// BORROW: cubature rule of the state; outlives this workspace
    private receiverCubatureRuleRef: CubatureRule | null = null;
    /// BORROW: cubature rule of the state; outlives this workspace
    private sourceCubatureRuleRef: CubatureRule | null = null;
    private readonly receiverNodes: Vector3Dd[];
    private readonly sourceNodes: Vector3Dd[];
    private readonly kernel: number[][];
    private maximumKernelValue = 0.0;
    private visibilityCount = 0; // Number of rays that "pass" occluders
    /// BORROW: counters of the state or of a worker; must outlive this workspace
    private readonly shadowStatisticsRef: RenderRayStatistics; // Not owned

    private readonly kernelDistance = [0.0];
    private readonly shadowTestDistance = [0.0];

    /// BORROW: `inShadowStatisticsRef`: kept in attribute `shadowStatisticsRef`
    public constructor(inShadowStatisticsRef: RenderRayStatistics) {
        this.shadowStatisticsRef = inShadowStatisticsRef;
        this.receiverNodes = [];
        this.sourceNodes = [];
        this.kernel = [];
        for (let i = 0; i < FormFactorWorkspace.MAXIMUM_CUBATURE_NODES; i++) {
            this.receiverNodes.push(new Vector3Dd());
            this.sourceNodes.push(new Vector3Dd());
            this.kernel.push(new Array<number>(FormFactorWorkspace.MAXIMUM_CUBATURE_NODES).fill(0.0));
        }
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public getLastReceiver(): GalerkinElement | null {
        return this.lastReceiverRef;
    }

    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public getLastSource(): GalerkinElement | null {
        return this.lastSourceRef;
    }

    /// ARENA: `receiverRef`, `sourceRef`: element of the `GalerkinElementTable` of the state; released with its tree by
    /// the solver
    public setLastPair(receiverRef: GalerkinElement, sourceRef: GalerkinElement): void {
        this.lastReceiverRef = receiverRef;
        this.lastSourceRef = sourceRef;
    }

    /// BORROW (return): attribute `receiverCubatureRuleRef`
    public getReceiverCubatureRule(): CubatureRule | null {
        return this.receiverCubatureRuleRef;
    }

    /// BORROW (return): attribute `sourceCubatureRuleRef`
    public getSourceCubatureRule(): CubatureRule | null {
        return this.sourceCubatureRuleRef;
    }

    /// BORROW: `ruleRef`: kept in attribute `receiverCubatureRuleRef`
    public setReceiverCubatureRule(ruleRef: CubatureRule | null): void {
        this.receiverCubatureRuleRef = ruleRef;
    }

    /// BORROW: `ruleRef`: kept in attribute `sourceCubatureRuleRef`
    public setSourceCubatureRule(ruleRef: CubatureRule | null): void {
        this.sourceCubatureRuleRef = ruleRef;
    }

    /// BORROW (return): attribute `receiverNodes`
    public getReceiverNodes(): Vector3Dd[] {
        return this.receiverNodes;
    }

    /// BORROW (return): attribute `sourceNodes`
    public getSourceNodes(): Vector3Dd[] {
        return this.sourceNodes;
    }

    /// BORROW (return): attribute `kernel`
    public getKernel(): number[][] {
        return this.kernel;
    }

    public getMaximumKernelValue(): number {
        return this.maximumKernelValue;
    }

    public setMaximumKernelValue(value: number): void {
        this.maximumKernelValue = value;
    }

    public getVisibilityCount(): number {
        return this.visibilityCount;
    }

    public setVisibilityCount(value: number): void {
        this.visibilityCount = value;
    }

    /// BORROW (return): attribute `shadowStatisticsRef`
    public getShadowStatistics(): RenderRayStatistics {
        return this.shadowStatisticsRef;
    }

    public getKernelDistance(): number[] {
        return this.kernelDistance;
    }

    public getShadowTestDistance(): number[] {
        return this.shadowTestDistance;
    }
}
