package interiors.radiosity;

import com.fasterxml.jackson.annotation.JsonProperty;

public enum JobState
{
    @JsonProperty("queued")
    QUEUED,
    @JsonProperty("running")
    RUNNING,
    @JsonProperty("done")
    DONE,
    @JsonProperty("failed")
    FAILED,
    @JsonProperty("canceled")
    CANCELED;

    public boolean isFinished()
    {
        return this != QUEUED && this != RUNNING;
    }
}
