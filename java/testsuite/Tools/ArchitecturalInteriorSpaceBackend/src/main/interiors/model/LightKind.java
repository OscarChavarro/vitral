package interiors.model;

import com.fasterxml.jackson.annotation.JsonProperty;

public enum LightKind
{
    @JsonProperty("ceilingPanel") CEILING_PANEL,
    @JsonProperty("lamp") LAMP,
    /** It hangs from the ceiling with a cord */
    @JsonProperty("hangingLamp") HANGING_LAMP,
    /** It stands on the piece of furniture that is under its foot, or on the floor */
    @JsonProperty("deskLamp") DESK_LAMP,
    @JsonProperty("daylight") DAYLIGHT
}
