package vsdk.toolkit.media.sound;

import java.util.concurrent.atomic.AtomicLong;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
The thread of a `BlockingSoundDevice` over lines that take the samples without waiting.
*/
class BlockingSoundDeviceTest
{
    private static final class CountingLine extends BlockingSoundDevice
    {
        private final long capacity;
        private final AtomicLong framesWritten = new AtomicLong(0);
        private final AtomicLong sum = new AtomicLong(0);
        private final boolean waiting;
        private boolean closed;

        private CountingLine(long inCapacity, boolean inWaiting)
        {
            capacity = inCapacity;
            waiting = inWaiting;
        }

        @Override
        protected boolean waitsWhenFull()
        {
            return waiting;
        }

        @Override
        protected boolean openLine(int sampleRate, int channels, int framesPerPeriod)
        {
            if ( capacity == 0 ) {
                return false;
            }
            setFormat(sampleRate, 2, framesPerPeriod);
            return true;
        }

        @Override
        protected boolean writeToLine(short[] samples, int frames)
        {
            for ( int i = 0; i < 2 * frames; i++ ) {
                sum.addAndGet(samples[i]);
            }
            return framesWritten.addAndGet(frames) < capacity;
        }

        @Override
        protected void closeLine()
        {
            closed = true;
        }
    }

    private static void fillWithOnes(short[] samples, int frames)
    {
        for ( int i = 0; i < 2 * frames; i++ ) {
            samples[i] = 1;
        }
    }

    /**
    The sounds of a game: what the line would take before it waits is not given,
    because it would be heard later
    */
    private static final class LiveSource implements SoundSource
    {
        @Override
        public void fill(short[] samples, int frames)
        {
            fillWithOnes(samples, frames);
        }

        @Override
        public boolean isLive()
        {
            return true;
        }
    }

    private static void waitFor(java.util.function.BooleanSupplier condition) throws InterruptedException
    {
        final long limit = System.nanoTime() + 10000000000L;
        while ( !condition.getAsBoolean() && System.nanoTime() < limit ) {
            Thread.sleep(1);
        }
    }

    @Test
    void asksTheSourceAtTheSpeedOfTheClockUntilItIsClosed() throws InterruptedException
    {
        CountingLine line = new CountingLine(Long.MAX_VALUE, false);

        final long start = System.nanoTime();
        assertThat(line.open(1000, 1, 10, BlockingSoundDeviceTest::fillWithOnes)).isTrue();
        assertThat(line.getChannels()).isEqualTo(2);
        waitFor(() -> line.framesWritten.get() >= 60);
        line.close();
        final double elapsed = (System.nanoTime() - start) / 1.0e9;

        final long written = line.framesWritten.get();
        assertThat(written).isGreaterThanOrEqualTo(60);
        assertThat((double)written).isLessThanOrEqualTo(elapsed * 1000.0 + 3 * 10);
        assertThat(line.sum.get()).isEqualTo(2 * written);
        assertThat(line.isOpen()).isFalse();
        assertThat(line.closed).isTrue();
        Thread.sleep(30);
        assertThat(line.framesWritten.get()).isEqualTo(written);
    }

    @Test
    void givesWithoutAPauseWhatALineTakesWhenItStarts() throws InterruptedException
    {
        CountingLine line = new CountingLine(Long.MAX_VALUE, true);

        final long start = System.nanoTime();
        assertThat(line.open(1000, 1, 10, BlockingSoundDeviceTest::fillWithOnes)).isTrue();
        waitFor(() -> line.framesWritten.get() >= 1000);
        line.close();
        final double elapsed = (System.nanoTime() - start) / 1.0e9;

        final double written = line.framesWritten.get();
        assertThat(written).isGreaterThan(elapsed * 1000.0 + 3 * 10);
        assertThat(written).isLessThanOrEqualTo(elapsed * 1000.0 + 1000.0 + 3 * 10);
    }

    @Test
    void asksALiveSourceAsLateAsItCan() throws InterruptedException
    {
        CountingLine line = new CountingLine(Long.MAX_VALUE, true);

        final long start = System.nanoTime();
        assertThat(line.open(1000, 1, 10, new LiveSource())).isTrue();
        waitFor(() -> line.framesWritten.get() >= 60);
        line.close();
        final double elapsed = (System.nanoTime() - start) / 1.0e9;

        assertThat((double)line.framesWritten.get()).isLessThanOrEqualTo(elapsed * 1000.0 + 3 * 10);
    }

    @Test
    void isNotOpenWhenTheLineFails() throws InterruptedException
    {
        CountingLine failing = new CountingLine(20, false);
        CountingLine missing = new CountingLine(0, false);

        assertThat(failing.open(1000, 1, 10, BlockingSoundDeviceTest::fillWithOnes)).isTrue();
        waitFor(() -> !failing.isOpen());
        assertThat(failing.isOpen()).isFalse();
        failing.close();
        assertThat(failing.closed).isTrue();
        assertThat(missing.open(1000, 1, 10, BlockingSoundDeviceTest::fillWithOnes)).isFalse();
        missing.close();
        assertThat(missing.closed).isFalse();
    }
}
