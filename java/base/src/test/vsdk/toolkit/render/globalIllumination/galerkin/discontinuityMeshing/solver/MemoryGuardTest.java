package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.solver;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The memory guard trips once.
*/
class MemoryGuardTest {
    @Test
    void theGuardTripsOverItsLimitOnly() {
        // Arrange: no process fits in one byte, and none has no limit
        MemoryGuard small = new MemoryGuard(1);
        MemoryGuard large = new MemoryGuard(1L << 62);
        MemoryGuard unlimited = new MemoryGuard(0);

        // Act / Assert
        expectFalse(small.isTripped());
        expectTrue(small.check());
        expectTrue(small.isTripped());
        expectTrue(small.getTrippedBytes() > 1);
        expectTrue(small.check());
        expectTrue(small.checkNow());
        expectTrue(small.getLimitBytes() == 1);
        expectFalse(large.checkNow());
        expectFalse(large.check());
        expectFalse(large.check());
        expectTrue(large.getTrippedBytes() == 0);
        expectFalse(unlimited.check());
        expectFalse(unlimited.checkNow());
        expectTrue(MemoryGuard.physicalBytes() > MemoryGuard.residentBytes());
    }
}
