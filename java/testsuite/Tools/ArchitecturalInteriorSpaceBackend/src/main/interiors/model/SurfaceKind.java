package interiors.model;

import com.fasterxml.jackson.annotation.JsonProperty;

/** What a surface is, for the material that it takes when nothing else gives it one */
public enum SurfaceKind
{
    @JsonProperty("floor") FLOOR,
    @JsonProperty("wall") WALL,
    @JsonProperty("ceiling") CEILING,
    @JsonProperty("partition") PARTITION,
    @JsonProperty("openingFrame") OPENING_FRAME,
    @JsonProperty("door") DOOR,
    @JsonProperty("window") WINDOW,
    @JsonProperty("outside") OUTSIDE
}
