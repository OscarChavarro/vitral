/**
The bits of the flags of a GalerkinElement (GalerkinElement.getFlags), kept
in the flags column of the GalerkinElementTable.
*/
export class GalerkinElementFlags {
    // Set for a cluster element, clear for a surface element
    public static readonly IS_CLUSTER_MASK = 0x01;
    // The element is, or contains, a surface emitting light spontaneously
    public static readonly IS_LIGHT_SOURCE_MASK = 0x02;
    // Set when all the interactions of a top-level element have been created
    public static readonly INTERACTIONS_CREATED_MASK = 0x04;

    private constructor() {}
}
