package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;

/**
The bits of the flags of a GalerkinElement (GalerkinElement.getFlags), kept
in the flags column of the GalerkinElementTable.
*/
public final class GalerkinElementFlags {
    // Set for a cluster element, clear for a surface element
    public static final int IS_CLUSTER_MASK = 0x01;
    // The element is, or contains, a surface emitting light spontaneously
    public static final int IS_LIGHT_SOURCE_MASK = 0x02;
    // Set when all the interactions of a top-level element have been created
    public static final int INTERACTIONS_CREATED_MASK = 0x04;

    private GalerkinElementFlags() {
    }
}
