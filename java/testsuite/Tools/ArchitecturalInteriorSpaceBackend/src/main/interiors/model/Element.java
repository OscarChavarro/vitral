package interiors.model;

import com.fasterxml.jackson.annotation.JsonSubTypes;
import com.fasterxml.jackson.annotation.JsonTypeInfo;

/** What an environment is made of. An element never changes: an edit puts another one with its id */
@JsonTypeInfo(use = JsonTypeInfo.Id.NAME, property = "type")
@JsonSubTypes({
    @JsonSubTypes.Type(value = Room.class, name = "room"),
    @JsonSubTypes.Type(value = Corridor.class, name = "corridor"),
    @JsonSubTypes.Type(value = Partition.class, name = "partition"),
    @JsonSubTypes.Type(value = Opening.class, name = "opening"),
    @JsonSubTypes.Type(value = Paint.class, name = "paint"),
    @JsonSubTypes.Type(value = Furniture.class, name = "furniture"),
    @JsonSubTypes.Type(value = Light.class, name = "light"),
    @JsonSubTypes.Type(value = SoundSource.class, name = "source"),
    @JsonSubTypes.Type(value = Microphone.class, name = "microphone"),
    @JsonSubTypes.Type(value = MicrophoneSet.class, name = "microphoneSet")
})
public sealed interface Element
    permits SurfacedElement, PlacedElement, Paint, MicrophoneSet
{
    String id();

    String name();
}
