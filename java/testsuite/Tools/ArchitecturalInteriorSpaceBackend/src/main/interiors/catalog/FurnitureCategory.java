package interiors.catalog;

import com.fasterxml.jackson.annotation.JsonProperty;

public enum FurnitureCategory
{
    @JsonProperty("seats") SEATS,
    @JsonProperty("surfaces") SURFACES,
    @JsonProperty("storage") STORAGE,
    @JsonProperty("walls") WALLS
}
