package vsdk.toolkit.environment.scene;

/**
How a `PreparedScene` finds the primitives a ray may hit. Every method gives
the same hits; they differ in how many primitives they test.
*/
public enum SceneIndexMethod {
    /** Every primitive, in the order of the table */
    BRUTE_FORCE,
    /** Binned SAH bounding volume hierarchy [WALD2007] */
    WALD2007_BINNED_SAH,
    /** Hierarchy of uniform grids [SNYD1987] */
    VOXEL_GRID
}
