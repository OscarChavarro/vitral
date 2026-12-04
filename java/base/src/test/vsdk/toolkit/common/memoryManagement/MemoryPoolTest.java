package vsdk.toolkit.common.memoryManagement;

import java.util.concurrent.atomic.AtomicInteger;
import java.util.function.Supplier;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import static org.assertj.core.api.Assertions.assertThat;

class MemoryPoolTest
{
    private static Supplier<StringBuilder> countingSupplier(AtomicInteger created)
    {
        return () -> new StringBuilder("item" + created.incrementAndGet());
    }

    @Test
    void given_expandedPool_when_everythingIsBorrowed_then_itemsAreDistinctAndNoneIsCreatedOnDemand()
    {
        // 1. Arrange
        final AtomicInteger created = new AtomicInteger();
        final MemoryPool<StringBuilder> pool = new MemoryPool<>(countingSupplier(created));

        // Action
        final boolean isExpanded = pool.expand(2);
        final StringBuilder first = pool.allocate(1);
        final StringBuilder second = pool.allocate(1);
        final StringBuilder exhausted = pool.allocate(1);

        // Assert
        assertThat(isExpanded).isTrue();
        assertThat(first).isNotNull().isNotSameAs(second);
        assertThat(second).isNotNull();
        assertThat(exhausted).isNull();
        assertThat(created).hasValue(2);
    }

    @Test
    void given_borrowedItems_when_freed_then_theyAreReturnedInStackOrder()
    {
        // 1. Arrange
        final MemoryPool<StringBuilder> pool =
            new MemoryPool<>(countingSupplier(new AtomicInteger()));
        pool.expand(3);
        pool.allocate(1);
        final StringBuilder second = pool.allocate(1);
        final StringBuilder third = pool.allocate(1);

        // Action
        pool.free(1);
        final StringBuilder afterOneFree = pool.allocate(1);
        pool.free(1);
        pool.free(1);
        final StringBuilder afterTwoFrees = pool.allocate(1);

        // Assert
        assertThat(afterOneFree).isSameAs(third);
        assertThat(afterTwoFrees).isSameAs(second);
    }

    @Test
    void given_borrowedItems_when_cleared_then_allOfThemAreAvailableAgain()
    {
        // 1. Arrange
        final AtomicInteger created = new AtomicInteger();
        final MemoryPool<StringBuilder> pool = new MemoryPool<>(countingSupplier(created));
        pool.expand(2);
        final StringBuilder first = pool.allocate(1);
        final StringBuilder second = pool.allocate(1);

        // Action
        pool.clear();
        final StringBuilder[] borrowedAgain = {pool.allocate(1), pool.allocate(1)};

        // Assert
        assertThat(borrowedAgain).containsExactlyInAnyOrder(first, second);
        assertThat(pool.allocate(1)).isNull();
        assertThat(created).hasValue(2);
    }

    @Test
    void given_nothingBorrowed_when_freed_then_theCapacityDoesNotGrow()
    {
        // 1. Arrange
        final MemoryPool<StringBuilder> pool =
            new MemoryPool<>(countingSupplier(new AtomicInteger()));
        pool.expand(1);

        // Action
        pool.free(1);
        final StringBuilder item = pool.allocate(1);

        // Assert
        assertThat(item).isNotNull();
        assertThat(pool.allocate(1)).isNull();
    }

    @ParameterizedTest
    @ValueSource(ints = {0, -1})
    void given_nonPositiveAmount_when_used_then_thePoolDoesNotChange(int amount)
    {
        // 1. Arrange
        final AtomicInteger created = new AtomicInteger();
        final MemoryPool<StringBuilder> pool = new MemoryPool<>(countingSupplier(created));
        pool.expand(1);
        final StringBuilder item = pool.allocate(1);

        // Action
        pool.free(amount);
        final boolean isExpanded = pool.expand(amount);
        final StringBuilder nothing = pool.allocate(amount);
        pool.free(1);

        // Assert
        assertThat(isExpanded).isTrue();
        assertThat(nothing).isNull();
        assertThat(created).hasValue(1);
        assertThat(pool.allocate(1)).isSameAs(item);
    }

    @Test
    void given_poolWithoutSupplier_when_expanded_then_itReportsTheFailure()
    {
        // 1. Arrange
        final MemoryPool<StringBuilder> pool = new MemoryPool<>(null);
        pool.init(1024L);

        // Action
        final boolean isExpanded = pool.expand(1);

        // Assert
        assertThat(isExpanded).isFalse();
        assertThat(pool.allocate(1)).isNull();
    }

    @Test
    void given_poolWithoutElements_when_used_then_nothingIsAllocatedNorFails()
    {
        // 1. Arrange
        final MemoryPool<StringBuilder> uninitialized =
            new MemoryPool<>(countingSupplier(new AtomicInteger()));
        final MemoryPool<StringBuilder> initialized =
            new MemoryPool<>(countingSupplier(new AtomicInteger()));

        // Action
        uninitialized.init(0L);
        uninitialized.free(1);
        uninitialized.clear();
        initialized.init(1024L);
        initialized.init(1024L);
        initialized.free(1);
        initialized.clear();

        // Assert
        assertThat(uninitialized.allocate(1)).isNull();
        assertThat(initialized.allocate(1)).isNull();
    }
}
