package interiors.model;

/** An element that has a point of the environment as its place */
public sealed interface PlacedElement extends Element
    permits Furniture, Light, SoundSource, Microphone
{
    /** @return its place, or null when it has the one of another element */
    Position position();

    PlacedElement withPosition(Position newPosition);

    /** @return the same element turned around its place, in degrees */
    PlacedElement turned(double angle);
}
