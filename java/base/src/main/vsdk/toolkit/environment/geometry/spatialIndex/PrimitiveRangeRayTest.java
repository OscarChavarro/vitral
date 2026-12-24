package vsdk.toolkit.environment.geometry.spatialIndex;

/**
Exact test of many primitives at once, in place of a `PrimitiveRayTest` call
per primitive: see `SceneRayQuery.closestHitInRanges`.

Java adaptation: in cpp the queries by ranges are templates on the class of
the test, which only needs this method; Java needs an interface that says so.
*/
public interface PrimitiveRangeRayTest {
    /**
    Tests the primitives at the positions [first, first + count) of
    `PreparedScene.getPrimitiveAt`, in this order (the ties depend on it).
    @param minimumT smallest accepted ray parameter, as the test defines it
    @param inOutBestT one-element holder: the largest accepted parameter, and
    on return the one of the accepted hit
    @param anyHit ends at the first accepted hit
    @param position one-element holder that receives the position of the
    accepted hit
    @return true if one was accepted
    */
    boolean testRange(int first, int count, double minimumT, double[] inOutBestT, boolean anyHit, int[] position);
}
