package vsdk.toolkit.common.statistics;

import java.util.List;

public final class SolidTextureStatistics
{
    private long callsToNoise;
    private long callsToDNoise;

    public SolidTextureStatistics()
    {
        reset();
    }

    public SolidTextureStatistics(List<SolidTextureStatistics> partsPerThread)
    {
        reset();
        if ( partsPerThread == null ) {
            return;
        }
        for ( SolidTextureStatistics part : partsPerThread ) {
            if ( part != null ) {
                callsToNoise += part.callsToNoise;
                callsToDNoise += part.callsToDNoise;
            }
        }
    }

    public void reset()
    {
        callsToNoise = 0L;
        callsToDNoise = 0L;
    }

    public long getCallsToNoise()
    {
        return callsToNoise;
    }

    public void setCallsToNoise(long value)
    {
        callsToNoise = value;
    }

    public long getCallsToDNoise()
    {
        return callsToDNoise;
    }

    public void setCallsToDNoise(long value)
    {
        callsToDNoise = value;
    }
}
