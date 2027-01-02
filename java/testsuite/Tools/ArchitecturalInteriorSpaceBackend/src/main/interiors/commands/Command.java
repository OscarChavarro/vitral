package interiors.commands;

import com.fasterxml.jackson.annotation.JsonSubTypes;
import com.fasterxml.jackson.annotation.JsonTypeInfo;

/**
An edit of an environment, which the interface, the agents and the tests ask for in the same way.

What a command does not say, and can be without it, is null.
*/
@JsonTypeInfo(use = JsonTypeInfo.Id.NAME, property = "command")
@JsonSubTypes({
    @JsonSubTypes.Type(value = EnvironmentUpdate.class, name = "environment_update"),
    @JsonSubTypes.Type(value = RoomAdd.class, name = "room_add"),
    @JsonSubTypes.Type(value = RoomAddPolygon.class, name = "room_add_polygon"),
    @JsonSubTypes.Type(value = CorridorAdd.class, name = "corridor_add"),
    @JsonSubTypes.Type(value = PartitionAdd.class, name = "partition_add"),
    @JsonSubTypes.Type(value = OpeningAdd.class, name = "opening_add"),
    @JsonSubTypes.Type(value = WallMove.class, name = "wall_move"),
    @JsonSubTypes.Type(value = CornerMove.class, name = "corner_move"),
    @JsonSubTypes.Type(value = CornerInsert.class, name = "corner_insert"),
    @JsonSubTypes.Type(value = CornerRemove.class, name = "corner_remove"),
    @JsonSubTypes.Type(value = ElementMove.class, name = "element_move"),
    @JsonSubTypes.Type(value = ElementTurn.class, name = "element_turn"),
    @JsonSubTypes.Type(value = ElementRemove.class, name = "element_remove"),
    @JsonSubTypes.Type(value = ElementUpdate.class, name = "element_update"),
    @JsonSubTypes.Type(value = SurfaceSetMaterial.class, name = "surface_set_material"),
    @JsonSubTypes.Type(value = SurfaceClear.class, name = "surface_clear"),
    @JsonSubTypes.Type(value = SurfacePaint.class, name = "surface_paint"),
    @JsonSubTypes.Type(value = DefaultSetMaterial.class, name = "default_set_material"),
    @JsonSubTypes.Type(value = MaterialAdd.class, name = "material_add"),
    @JsonSubTypes.Type(value = MaterialUpdate.class, name = "material_update"),
    @JsonSubTypes.Type(value = MaterialRemove.class, name = "material_remove"),
    @JsonSubTypes.Type(value = FurnitureAdd.class, name = "furniture_add"),
    @JsonSubTypes.Type(value = LightAdd.class, name = "light_add"),
    @JsonSubTypes.Type(value = SourceAdd.class, name = "source_add"),
    @JsonSubTypes.Type(value = SourceSetSound.class, name = "source_set_sound"),
    @JsonSubTypes.Type(value = MicrophoneAdd.class, name = "microphone_add"),
    @JsonSubTypes.Type(value = MicrophoneSetAdd.class, name = "microphone_set_add"),
    @JsonSubTypes.Type(value = HeadAdd.class, name = "head_add"),
    @JsonSubTypes.Type(value = MicrophoneSetUngroup.class, name = "microphone_set_ungroup"),
    @JsonSubTypes.Type(value = Batch.class, name = "batch")
})
public interface Command
{
    /** @throws interiors.rules.InvalidCommandException when it cannot be done */
    void apply(EnvironmentEditor editor);
}
