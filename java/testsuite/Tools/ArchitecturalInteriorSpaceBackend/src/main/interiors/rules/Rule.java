package interiors.rules;

import com.fasterxml.jackson.annotation.JsonProperty;

/** Why a command is not accepted */
public enum Rule
{
    @JsonProperty("malformed") MALFORMED,
    @JsonProperty("outOfRange") OUT_OF_RANGE,
    @JsonProperty("unknownElement") UNKNOWN_ELEMENT,
    @JsonProperty("wrongKind") WRONG_KIND,
    @JsonProperty("duplicatedId") DUPLICATED_ID,
    @JsonProperty("unknownSurface") UNKNOWN_SURFACE,
    @JsonProperty("unknownMaterial") UNKNOWN_MATERIAL,
    @JsonProperty("materialInUse") MATERIAL_IN_USE,
    @JsonProperty("outlineNotSimple") OUTLINE_NOT_SIMPLE,
    @JsonProperty("spacesTooNear") SPACES_TOO_NEAR,
    @JsonProperty("openingOutsideWall") OPENING_OUTSIDE_WALL,
    @JsonProperty("openingNeedsFloor") OPENING_NEEDS_FLOOR,
    @JsonProperty("openingWithoutWall") OPENING_WITHOUT_WALL,
    @JsonProperty("openingHalfBlocked") OPENING_HALF_BLOCKED,
    @JsonProperty("openingsMeet") OPENINGS_MEET,
    @JsonProperty("partitionOutsideSpace") PARTITION_OUTSIDE_SPACE,
    @JsonProperty("partitionInWall") PARTITION_IN_WALL,
    @JsonProperty("partitionBlocksOpening") PARTITION_BLOCKS_OPENING,
    @JsonProperty("paintOutsideWall") PAINT_OUTSIDE_WALL,
    @JsonProperty("outsideSpaces") OUTSIDE_SPACES,
    @JsonProperty("lightNeedsAir") LIGHT_NEEDS_AIR,
    @JsonProperty("unknownFurniture") UNKNOWN_FURNITURE,
    @JsonProperty("furnitureNeedsPlace") FURNITURE_NEEDS_PLACE,
    @JsonProperty("furnitureNeedsWall") FURNITURE_NEEDS_WALL,
    @JsonProperty("furnitureBlocksOpening") FURNITURE_BLOCKS_OPENING,
    @JsonProperty("nothingToUndo") NOTHING_TO_UNDO,
    @JsonProperty("nothingToRedo") NOTHING_TO_REDO
}
