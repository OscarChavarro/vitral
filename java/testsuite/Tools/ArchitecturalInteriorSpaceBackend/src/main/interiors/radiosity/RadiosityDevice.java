package interiors.radiosity;

import com.fasterxml.jackson.annotation.JsonProperty;

/** Where a solution is computed. It is never changed by the program when the chosen one cannot be used */
public enum RadiosityDevice
{
    @JsonProperty("gpu")
    GPU,
    @JsonProperty("cpu")
    CPU
}
