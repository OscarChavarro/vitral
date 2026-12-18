package vsdk.toolkit.media.sound;

import javax.sound.sampled.AudioFormat;
import javax.sound.sampled.AudioSystem;
import javax.sound.sampled.LineUnavailableException;
import javax.sound.sampled.SourceDataLine;

import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.VSDK;

/**
The `SoundDevice` of the JDK: a line of the default mixer of the Java Sound
API (`javax.sound.sampled`), of signed samples of 16 bits, little endian
*/
public class JavaSoundDevice extends BlockingSoundDevice
{
    private static final int BITS = 16;

    private SourceDataLine line;
    private byte[] bytes;

    @Override
    protected boolean openLine(int sampleRate, int channels, int framesPerPeriod)
    {
        final AudioFormat format = new AudioFormat(sampleRate, BITS, channels, true, false);
        final int periodSize = framesPerPeriod * format.getFrameSize();
        try {
            line = AudioSystem.getSourceDataLine(format);
            line.open(format, BUFFERED_PERIODS * periodSize);
        }
        catch ( LineUnavailableException | IllegalArgumentException | SecurityException e ) {
            Logger.reportMessage(this, VSDK.WARNING, "openLine", "No line plays the sound: " + e.getMessage());
            line = null;
            return false;
        }
        bytes = new byte[periodSize];
        setFormat(sampleRate, channels, framesPerPeriod);
        line.start();
        return true;
    }

    @Override
    protected boolean writeToLine(short[] samples, int frames)
    {
        final int count = frames * getChannels();
        for ( int i = 0; i < count; i++ ) {
            bytes[2 * i] = (byte)samples[i];
            bytes[2 * i + 1] = (byte)(samples[i] >> 8);
        }
        return line.write(bytes, 0, 2 * count) == 2 * count;
    }

    @Override
    protected void closeLine()
    {
        line.stop();
        line.flush();
        line.close();
        line = null;
    }
}
