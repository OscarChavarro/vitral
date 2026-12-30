import { ColorRgb } from "../../../../../common/color/ColorRgb.js";
import type { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { GalerkinVisibilityQuery } from "../../shaftCulling/GalerkinVisibilityQuery.js";
import type { TriangleElement } from "../hierarchy/TriangleElement.js";
import type { WorkerScratch } from "../solver/WorkerScratch.js";
import { TriangleFormFactor } from "../transport/TriangleFormFactor.js";
import type { ClusterEndpoint } from "./ClusterEndpoint.js";
import type { ClusterPair } from "./ClusterPair.js";

/**
Fixed-sample form-factor estimate for pairs containing a cluster.
Every sample pair uses the cosines of its two triangles (both must face
each other), not the isotropic cosine 1/4 of [SILL1995a] (decision 15).
Coincident samples require subdivision; the estimate alone is not valid.
*/
export class ClusterTransport {
    // Distinct interior locations remain distinct when several area samples
    // select the same triangle; repeated centroids hide spatial variation.
    private static readonly SAMPLE_U: readonly number[] = [0.2, 0.6, 0.2, 1.0 / 3.0];
    private static readonly SAMPLE_V: readonly number[] = [0.2, 0.2, 0.6, 1.0 / 3.0];

    private formFactor: number;
    private minimumFactor: number;
    private maximumFactor: number;
    private coincidentSamples: boolean;

    public constructor() {
        this.formFactor = 0.0;
        this.minimumFactor = 0.0;
        this.maximumFactor = 0.0;
        this.coincidentSamples = false;
    }

    private static sampleCount(endpoint: ClusterEndpoint): number {
        /// ARENA: result of `ClusterEndpoint.getCluster`; valid in this function
        const clusterRef = endpoint.getCluster();
        return clusterRef !== null ? clusterRef.getNumberOfSamples() : 4;
    }

    /// ARENA (return): element of the tree of its `PatchMesh`; released with the patch mesh
    private static sampleTriangle(endpoint: ClusterEndpoint, index: number): TriangleElement {
        /// ARENA: result of `ClusterEndpoint.getCluster`; valid in this function
        const clusterRef = endpoint.getCluster();
        return clusterRef !== null ? clusterRef.getSample(index)! : endpoint.getTriangle()!;
    }

    private static surfaceArea(endpoint: ClusterEndpoint): number {
        /// ARENA: result of `ClusterEndpoint.getCluster`; valid in this function
        const clusterRef = endpoint.getCluster();
        return clusterRef !== null ? clusterRef.getArea() : endpoint.getTriangle()!.getArea();
    }

    /// BORROW: `triangleRef`: valid during the call
    private static samplePoint(triangleRef: TriangleElement, index: number): Vector3Dd {
        return triangleRef.spacePointAt(ClusterTransport.SAMPLE_U[index % 4]!, ClusterTransport.SAMPLE_V[index % 4]!);
    }

    /// BORROW: `visibilityQueryRef`, `scratchRef`: valid during the call
    public evaluate(
        pair: ClusterPair,
        visibilityQueryRef: GalerkinVisibilityQuery,
        scratchRef: WorkerScratch,
        epsilon: number,
    ): void {
        const receiver = pair.getReceiver();
        const source = pair.getSource();
        const nr = ClusterTransport.sampleCount(receiver);
        const ns = ClusterTransport.sampleCount(source);
        this.formFactor = this.minimumFactor = this.maximumFactor = 0.0;
        this.coincidentSamples = false;
        if (nr === 0 || ns === 0) {
            return;
        }
        for (let i = 0; i < nr; i++) {
            /// BORROW: result of `ClusterTransport.sampleTriangle`; valid in this function
            const rRef = ClusterTransport.sampleTriangle(receiver, i);
            const x = ClusterTransport.samplePoint(rRef, i);
            let point = 0.0;
            for (let j = 0; j < ns; j++) {
                /// BORROW: result of `ClusterTransport.sampleTriangle`; valid in this function
                const sRef = ClusterTransport.sampleTriangle(source, j);
                const y = ClusterTransport.samplePoint(sRef, j);
                let direction = x.subtract(y);
                const distance = direction.length();
                if (distance < epsilon || distance === 0.0) {
                    this.coincidentSamples = true;
                    continue;
                }
                direction = direction.multiply(1.0 / distance);
                // The cosines of the sample triangles, not the isotropic 1/4 of
                // [SILL1995a]: tried on the cube (decision 15), the isotropic term
                // underestimates the error of the cluster links of flat clusters
                // facing each other and stops their refinement early
                const cs = direction.dotProduct(sRef.getMesh().getFrame().getNormal());
                const cr = -direction.dotProduct(rRef.getMesh().getFrame().getNormal());
                if (cs <= 0.0 || cr <= 0.0) {
                    continue;
                }
                if (TriangleFormFactor.unoccluded(x, y, rRef, sRef, visibilityQueryRef, scratchRef, epsilon)) {
                    point += (cr * cs) / (Math.PI * distance * distance);
                }
            }
            point *= ClusterTransport.surfaceArea(source) / ns;
            if (point > 1.0) {
                point = 1.0;
            }
            if (i === 0 || point < this.minimumFactor) {
                this.minimumFactor = point;
            }
            if (i === 0 || point > this.maximumFactor) {
                this.maximumFactor = point;
            }
            this.formFactor += point / nr;
        }
    }

    public getFormFactor(): number {
        return this.formFactor;
    }

    public getMinimumFactor(): number {
        return this.minimumFactor;
    }

    public getMaximumFactor(): number {
        return this.maximumFactor;
    }

    public hasCoincidentSamples(): boolean {
        return this.coincidentSamples;
    }

    public estimateError(pair: ClusterPair): ColorRgb {
        const receiver = pair.getReceiver();
        const source = pair.getSource();
        /// ARENA: result of `ClusterEndpoint.getCluster`; valid in this function
        const receiverClusterRef = receiver.getCluster();
        /// ARENA: result of `ClusterEndpoint.getCluster`; valid in this function
        const sourceClusterRef = source.getCluster();
        const rho =
            receiverClusterRef !== null
                ? receiverClusterRef.getMaximumReflectance()
                : receiver.getTriangle()!.getMesh().getReflectance();
        const low =
            sourceClusterRef !== null ? sourceClusterRef.getMinimumRadiance() : source.getTriangle()!.getRadiance();
        const high =
            sourceClusterRef !== null ? sourceClusterRef.getMaximumRadiance() : source.getTriangle()!.getRadiance();
        // Sampled extrema are an estimate, not a guaranteed mathematical bound
        // on form-factor or visibility variation between samples.
        return rho
            .multiply(high.multiply(this.maximumFactor).subtract(low.multiply(this.minimumFactor)))
            .maximum(new ColorRgb());
    }
}
