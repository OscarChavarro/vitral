package interiors.catalog;

import com.fasterxml.jackson.annotation.JsonProperty;

/** What holds a piece */
public enum FurniturePlace
{
    @JsonProperty("floor") FLOOR,
    @JsonProperty("wall") WALL
}
