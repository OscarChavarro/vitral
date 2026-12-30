package vsdk.toolkit.mathCore.statistics;

import java.util.List;

public final class SolidTextureStatistics
{
    private long callsToNoise;
    private long callsToDNoise;

    public SolidTextureStatistics()
    {
        reset();
    }

    /// BORROW: `partsPerThreadRef`: valid during the call.
    public SolidTextureStatistics(List<SolidTextureStatistics> partsPerThreadRef)
    {
        reset();
        if ( partsPerThreadRef == null ) {
            return;
        }
        /// BORROW: element of `partsPerThreadRef`; valid in this method.
        for ( SolidTextureStatistics partRef : partsPerThreadRef ) {
            if ( partRef != null ) {
                callsToNoise += partRef.callsToNoise;
                callsToDNoise += partRef.callsToDNoise;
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
