package interiors.radiosity;

import com.fasterxml.jackson.annotation.JsonProperty;

/** How fine a solution is, and so how long it takes. The thresholds are relative, as `rpk` takes them */
public enum RadiosityQuality
{
    @JsonProperty("draft")
    DRAFT(6, "1e-5"),
    @JsonProperty("final")
    FINAL(10, "1e-6");

    /** Of the smallest element: smaller ones make a file that the page reads slowly, and no visible difference */
    static final String SMALLEST_AREA = "1e-5";

    private final int iterations;
    private final String linkError;

    RadiosityQuality(int iterations, String linkError)
    {
        this.iterations = iterations;
        this.linkError = linkError;
    }

    public int getIterations()
    {
        return iterations;
    }

    String getLinkError()
    {
        return linkError;
    }
}
