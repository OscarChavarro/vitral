package vsdk.toolkit.media.sound;

import java.util.concurrent.atomic.AtomicLong;

/**
A `SoundDevice` over a platform that takes the samples with a call that waits
while its buffer is full (the lines of Java Sound, `snd_pcm_writei` of ALSA):
a thread asks the source for each period and writes it. The adapter only
opens the line, writes a period and closes the line.
*/
public abstract class BlockingSoundDevice implements SoundDevice, Runnable
{
    /// The periods that the buffer of the platform holds
    public static final int BUFFERED_PERIODS = 2;

    private static final long NANOSECONDS = 1000000000L;
    private static final long NANOSECONDS_OF_MILLISECOND = 1000000L;
    private static final long MOST_NANOSECONDS_AHEAD = NANOSECONDS;

    private int sampleRate;
    private int channels;
    private int framesPerPeriod;
    private short[] period;
    /// BORROW: source of the caller; must live until `close`; null when closed.
    private SoundSource sourceRef;
    /// 1 while the thread must go on
    private final AtomicLong running;
    /// OWN: joined in `close`; released with this object.
    private Thread thread;

    protected BlockingSoundDevice()
    {
        running = new AtomicLong(0);
    }

    /**
    Opens the line near a format, with a buffer of BUFFERED_PERIODS periods,
    and tells the one it has with `setFormat`. False when it can not.
    */
    protected abstract boolean openLine(int nearSampleRate, int nearChannels, int nearFramesPerPeriod);

    /**
    Writes frames to the line, waiting while its buffer is full; it gives up
    when `isOpen` is false. False when the line failed and can not go on.
    */
    /// BORROW: `samplesRef`: valid during the call.
    protected abstract boolean writeToLine(short[] samplesRef, int frames);

    protected abstract void closeLine();

    /**
    False for a line that takes the samples without ever waiting, as the null
    device of ALSA: the thread keeps the pace of the clock by itself
    */
    protected boolean waitsWhenFull()
    {
        return true;
    }

    protected void setFormat(int inSampleRate, int inChannels, int inFramesPerPeriod)
    {
        sampleRate = inSampleRate;
        channels = inChannels;
        framesPerPeriod = inFramesPerPeriod;
    }

    /// BORROW: `inSourceRef`: source of the caller; must live until `close`.
    @Override
    public boolean open(int inSampleRate, int inChannels, int inFramesPerPeriod, SoundSource inSourceRef)
    {
        close();
        if ( !openLine(inSampleRate, inChannels, inFramesPerPeriod) ) {
            return false;
        }
        period = new short[framesPerPeriod * channels];
        sourceRef = inSourceRef;
        running.set(1);
        thread = new Thread(this);
        thread.setName("SoundDevice");
        thread.setDaemon(true);
        thread.start();
        return true;
    }

    @Override
    public void close()
    {
        if ( thread == null ) {
            return;
        }
        running.set(0);
        try {
            thread.join();
        }
        catch ( InterruptedException e ) {
            Thread.currentThread().interrupt();
        }
        thread = null;
        closeLine();
        sourceRef = null;
        period = null;
    }

    @Override
    public boolean isOpen()
    {
        return running.get() != 0;
    }

    @Override
    public int getSampleRate()
    {
        return sampleRate;
    }

    @Override
    public int getChannels()
    {
        return channels;
    }

    @Override
    public int getFramesPerPeriod()
    {
        return framesPerPeriod;
    }

    /**
    The loop of the thread. The pace is the one of `writeToLine`, which waits
    while the line is full: the line may take much more than its buffer when it
    starts, as the sound servers do, and it must be given without a pause. The
    thread sleeps when it is ahead of the clock by more than the buffer and
    MOST_NANOSECONDS_AHEAD, or only the buffer when the line does not wait or
    the source is live: what a sound server takes before it waits is then heard
    later.
    */
    @Override
    public void run()
    {
        final long start = System.nanoTime();
        final long allowed = waitsWhenFull() && !sourceRef.isLive() ? MOST_NANOSECONDS_AHEAD : 0;
        long framesWritten = 0;
        while ( isOpen() ) {
            final long ahead = (framesWritten - (long)BUFFERED_PERIODS * framesPerPeriod) * NANOSECONDS / sampleRate -
                (System.nanoTime() - start) - allowed;
            if ( ahead > 0 ) {
                sleep(ahead / NANOSECONDS_OF_MILLISECOND + 1);
            }
            sourceRef.fill(period, framesPerPeriod);
            framesWritten += framesPerPeriod;
            if ( !writeToLine(period, framesPerPeriod) ) {
                running.set(0);
            }
        }
    }

    private static void sleep(long milliseconds)
    {
        try {
            Thread.sleep(milliseconds);
        }
        catch ( InterruptedException e ) {
            Thread.currentThread().interrupt();
        }
    }
}
