/**
The option values of the discontinuity meshing radiance method
(doc/discontinuityMeshing.md). Immutable: a new configuration replaces the
old one between solves, never during a solve.
*/
export class DiscontinuityMeshingConfiguration {
    // 0: one thread per online processor
    private static readonly DEFAULT_NUMBER_OF_THREADS = 0;
    // As the Galerkin engine's defaults
    private static readonly DEFAULT_LINK_ERROR_THRESHOLD = 1e-5;
    private static readonly DEFAULT_MINIMUM_ELEMENT_AREA = 1e-6;
    // The defaults of the enumerations (DiscontinuityMode, LocalPass, Shading) are
    // set in the constructor: the enumerations are declared after the class
    // Decision 6: the primary sources only
    private static readonly DEFAULT_SOURCE_LEVELS = 1;
    // 0: a fraction of the physical memory
    private static readonly DEFAULT_MEMORY_LIMIT = 0.0;
    private static readonly DEFAULT_MEMORY_FRACTION = 0.5;
    private static readonly BYTES_PER_GIB = 1024.0 * 1024.0 * 1024.0;

    private readonly numberOfThreads: number;
    private readonly linkErrorThreshold: number;
    private readonly minimumElementArea: number;
    private readonly discontinuities: DiscontinuityMeshingConfiguration.DiscontinuityMode;
    private readonly sourceLevels: number;
    private readonly localPass: DiscontinuityMeshingConfiguration.LocalPass;
    private readonly shading: DiscontinuityMeshingConfiguration.Shading;
    private readonly segmentsOutput: string;
    private readonly elementsOutput: string;
    private readonly memoryLimit: number;

    /** The defaults */
    public constructor();
    /**
    @param inNumberOfThreads threads of the solver; 0 or less: one per online
    processor
    @param inLinkErrorThreshold link error threshold, relative to the largest
    self-emitted power of a patch (power error norm, as Galerkin's default)
    @param inMinimumElementArea area of the smallest element that may be
    split, relative to the total area of the scene
    @param inDiscontinuities the discontinuities located
    @param inSourceLevels the sources up to this level cast discontinuities
    (1: the emitters only)
    @param inLocalPass the triangulation of the local pass
    @param inShading the node values of the local pass
    @param inSegmentsOutput file for the segments of every patch, empty for none
    @param inElementsOutput file for the leaf elements and their radiance after
    every iteration, empty for none
    @param inMemoryLimit resident memory of the process, in GiB, beyond which
    the solve stops with an error; 0 or less: half of the physical memory
    */
    public constructor(
        inNumberOfThreads: number,
        inLinkErrorThreshold: number,
        inMinimumElementArea: number,
        inDiscontinuities: DiscontinuityMeshingConfiguration.DiscontinuityMode,
        inSourceLevels: number,
        inLocalPass: DiscontinuityMeshingConfiguration.LocalPass,
        inShading: DiscontinuityMeshingConfiguration.Shading,
        inSegmentsOutput: string,
        inElementsOutput: string,
        inMemoryLimit: number,
    );
    public constructor(
        inNumberOfThreads?: number,
        inLinkErrorThreshold?: number,
        inMinimumElementArea?: number,
        inDiscontinuities?: DiscontinuityMeshingConfiguration.DiscontinuityMode,
        inSourceLevels?: number,
        inLocalPass?: DiscontinuityMeshingConfiguration.LocalPass,
        inShading?: DiscontinuityMeshingConfiguration.Shading,
        inSegmentsOutput?: string,
        inElementsOutput?: string,
        inMemoryLimit?: number,
    ) {
        if (inNumberOfThreads === undefined) {
            this.numberOfThreads = DiscontinuityMeshingConfiguration.DEFAULT_NUMBER_OF_THREADS;
            this.linkErrorThreshold = DiscontinuityMeshingConfiguration.DEFAULT_LINK_ERROR_THRESHOLD;
            this.minimumElementArea = DiscontinuityMeshingConfiguration.DEFAULT_MINIMUM_ELEMENT_AREA;
            this.discontinuities = DiscontinuityMeshingConfiguration.DiscontinuityMode.EVENT_DISCONTINUITIES;
            this.sourceLevels = DiscontinuityMeshingConfiguration.DEFAULT_SOURCE_LEVELS;
            this.localPass = DiscontinuityMeshingConfiguration.LocalPass.DELAUNAY_LOCAL_PASS;
            this.shading = DiscontinuityMeshingConfiguration.Shading.SHADING_D;
            this.segmentsOutput = "";
            this.elementsOutput = "";
            this.memoryLimit = DiscontinuityMeshingConfiguration.DEFAULT_MEMORY_LIMIT;
            return;
        }
        this.numberOfThreads = Math.trunc(inNumberOfThreads);
        this.linkErrorThreshold = inLinkErrorThreshold!;
        this.minimumElementArea = inMinimumElementArea!;
        this.discontinuities = inDiscontinuities!;
        this.sourceLevels = inSourceLevels! < 1 ? 1 : Math.trunc(inSourceLevels!);
        this.localPass = inLocalPass!;
        this.shading = inShading!;
        this.segmentsOutput = inSegmentsOutput!;
        this.elementsOutput = inElementsOutput!;
        this.memoryLimit = inMemoryLimit!;
    }

    public getNumberOfThreads(): number {
        return this.numberOfThreads;
    }

    public getLinkErrorThreshold(): number {
        return this.linkErrorThreshold;
    }

    public getMinimumElementArea(): number {
        return this.minimumElementArea;
    }

    public getDiscontinuities(): DiscontinuityMeshingConfiguration.DiscontinuityMode {
        return this.discontinuities;
    }

    public getSourceLevels(): number {
        return this.sourceLevels;
    }

    public getLocalPass(): DiscontinuityMeshingConfiguration.LocalPass {
        return this.localPass;
    }

    public getShading(): DiscontinuityMeshingConfiguration.Shading {
        return this.shading;
    }

    public getSegmentsOutput(): string {
        return this.segmentsOutput;
    }

    public getElementsOutput(): string {
        return this.elementsOutput;
    }

    public getMemoryLimit(): number {
        return this.memoryLimit;
    }

    /**
    The threads to run: getNumberOfThreads(), or the online processors when
    it is 0 or less. TypeScript: the processors are the host's
    navigator.hardwareConcurrency (1 when it does not tell)
    */
    public resolveNumberOfThreads(): number {
        let threads = this.numberOfThreads;
        if (threads <= 0) {
            const host = (globalThis as { navigator?: { hardwareConcurrency?: number } }).navigator;
            threads = Math.trunc(host?.hardwareConcurrency ?? 1);
        }
        return threads < 1 ? 1 : threads;
    }

    /** The memory limit in bytes: getMemoryLimit(), or the default fraction of the physical memory */
    public resolveMemoryLimitBytes(physicalBytes: number): number {
        if (this.memoryLimit > 0.0) {
            return Math.trunc(this.memoryLimit * DiscontinuityMeshingConfiguration.BYTES_PER_GIB);
        }
        return Math.trunc(DiscontinuityMeshingConfiguration.DEFAULT_MEMORY_FRACTION * physicalBytes);
    }
}

export namespace DiscontinuityMeshingConfiguration {
    /** Which discontinuities are located and drive the splitting */
    export enum DiscontinuityMode {
        // Bisection only: triangle hierarchical radiosity
        NO_DISCONTINUITIES = 0,
        // Contact lines only
        CONTACT_DISCONTINUITIES = 1,
        // Contact lines and the EV and VE events of the sources up to the source levels
        EVENT_DISCONTINUITIES = 2,
    }

    /** The triangulation of the local pass */
    export enum LocalPass {
        // No local pass: the leaf radiance, also with smooth shading
        NO_LOCAL_PASS = 0,
        DELAUNAY_LOCAL_PASS = 1,
        CONFORMING_LOCAL_PASS = 2,
        REFINED_LOCAL_PASS = 3,
    }

    /** The node values of the local pass ([LISC1993] section 6) */
    export enum Shading {
        SHADING_A = 0,
        SHADING_B = 1,
        SHADING_D = 2,
    }
}
