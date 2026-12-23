package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing;

/**
The option values of the discontinuity meshing radiance method
(doc/discontinuityMeshing.md). Immutable: a new configuration replaces the
old one between solves, never during a solve.
*/
public final class DiscontinuityMeshingConfiguration {
    /** Which discontinuities are located and drive the splitting */
    public enum DiscontinuityMode {
        // Bisection only: triangle hierarchical radiosity
        NO_DISCONTINUITIES,
        // Contact lines only
        CONTACT_DISCONTINUITIES,
        // Contact lines and the EV and VE events of the sources up to the source levels
        EVENT_DISCONTINUITIES
    }

    /** The triangulation of the local pass */
    public enum LocalPass {
        // No local pass: the leaf radiance, also with smooth shading
        NO_LOCAL_PASS,
        DELAUNAY_LOCAL_PASS,
        CONFORMING_LOCAL_PASS,
        REFINED_LOCAL_PASS
    }

    /** The node values of the local pass ([LISC1993] section 6) */
    public enum Shading {
        SHADING_A,
        SHADING_B,
        SHADING_D
    }

    // 0: one thread per online processor
    private static final int DEFAULT_NUMBER_OF_THREADS = 0;
    // As the Galerkin engine's defaults
    private static final double DEFAULT_LINK_ERROR_THRESHOLD = 1e-5;
    private static final double DEFAULT_MINIMUM_ELEMENT_AREA = 1e-6;
    private static final DiscontinuityMode DEFAULT_DISCONTINUITIES = DiscontinuityMode.EVENT_DISCONTINUITIES;
    // Decision 6: the primary sources only
    private static final int DEFAULT_SOURCE_LEVELS = 1;
    private static final LocalPass DEFAULT_LOCAL_PASS = LocalPass.DELAUNAY_LOCAL_PASS;
    private static final Shading DEFAULT_SHADING = Shading.SHADING_D;
    // 0: a fraction of the physical memory
    private static final double DEFAULT_MEMORY_LIMIT = 0.0;
    private static final double DEFAULT_MEMORY_FRACTION = 0.5;
    private static final double BYTES_PER_GIB = 1024.0 * 1024.0 * 1024.0;

    private final int numberOfThreads;
    private final double linkErrorThreshold;
    private final double minimumElementArea;
    private final DiscontinuityMode discontinuities;
    private final int sourceLevels;
    private final LocalPass localPass;
    private final Shading shading;
    private final String segmentsOutput;
    private final String elementsOutput;
    private final double memoryLimit;

    /** The defaults */
    public DiscontinuityMeshingConfiguration() {
        numberOfThreads = DEFAULT_NUMBER_OF_THREADS;
        linkErrorThreshold = DEFAULT_LINK_ERROR_THRESHOLD;
        minimumElementArea = DEFAULT_MINIMUM_ELEMENT_AREA;
        discontinuities = DEFAULT_DISCONTINUITIES;
        sourceLevels = DEFAULT_SOURCE_LEVELS;
        localPass = DEFAULT_LOCAL_PASS;
        shading = DEFAULT_SHADING;
        segmentsOutput = "";
        elementsOutput = "";
        memoryLimit = DEFAULT_MEMORY_LIMIT;
    }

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
    public DiscontinuityMeshingConfiguration(
        int inNumberOfThreads,
        double inLinkErrorThreshold,
        double inMinimumElementArea,
        DiscontinuityMode inDiscontinuities,
        int inSourceLevels,
        LocalPass inLocalPass,
        Shading inShading,
        String inSegmentsOutput,
        String inElementsOutput,
        double inMemoryLimit) {
        numberOfThreads = inNumberOfThreads;
        linkErrorThreshold = inLinkErrorThreshold;
        minimumElementArea = inMinimumElementArea;
        discontinuities = inDiscontinuities;
        sourceLevels = inSourceLevels < 1 ? 1 : inSourceLevels;
        localPass = inLocalPass;
        shading = inShading;
        segmentsOutput = inSegmentsOutput;
        elementsOutput = inElementsOutput;
        memoryLimit = inMemoryLimit;
    }

    public int getNumberOfThreads() {
        return numberOfThreads;
    }

    public double getLinkErrorThreshold() {
        return linkErrorThreshold;
    }

    public double getMinimumElementArea() {
        return minimumElementArea;
    }

    public DiscontinuityMode getDiscontinuities() {
        return discontinuities;
    }

    public int getSourceLevels() {
        return sourceLevels;
    }

    public LocalPass getLocalPass() {
        return localPass;
    }

    public Shading getShading() {
        return shading;
    }

    public String getSegmentsOutput() {
        return segmentsOutput;
    }

    public String getElementsOutput() {
        return elementsOutput;
    }

    public double getMemoryLimit() {
        return memoryLimit;
    }

    /** The threads to run: getNumberOfThreads(), or the online processors when it is 0 or less */
    public int resolveNumberOfThreads() {
        int threads = numberOfThreads;
        if ( threads <= 0 ) {
            threads = Runtime.getRuntime().availableProcessors();
        }
        return threads < 1 ? 1 : threads;
    }

    /** The memory limit in bytes: getMemoryLimit(), or the default fraction of the physical memory */
    public long resolveMemoryLimitBytes(long physicalBytes) {
        if ( memoryLimit > 0.0 ) {
            return (long)(memoryLimit * BYTES_PER_GIB);
        }
        return (long)(DEFAULT_MEMORY_FRACTION * (double)physicalBytes);
    }
}
