package interiors.acoustics;

import com.fasterxml.jackson.annotation.JsonProperty;

/**
What is in the middle of a cell. When the outside of the walls is not in the model, a cell can have more than that:
there, one that goes through a wall to the outside is of the one that its middle has.
*/
public enum CellKind
{
    /** Of a room, a corridor or an opening */
    @JsonProperty("air") AIR,
    @JsonProperty("wall") WALL,
    @JsonProperty("furniture") FURNITURE,
    @JsonProperty("outside") OUTSIDE
}
