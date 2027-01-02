package interiors.model;

/**
A rectangle that gives light downwards, or a window with the light of the day.

@param window the opening that gives the light of the day; null for the others
@param position center of the rectangle; null for a window. A ceiling panel takes its height from its
    ceiling, and a desk lamp from what it stands on
@param sizeX size along its own axis; null for a window, as `sizeY`
@param emittance in watts for each square meter
*/
public record Light(
    String id,
    String name,
    LightKind kind,
    String window,
    Position position,
    double yaw,
    Double sizeX,
    Double sizeY,
    Color color,
    double emittance) implements PlacedElement
{
    @Override
    public Light withPosition(Position newPosition)
    {
        return new Light(id, name, kind, window, newPosition, yaw, sizeX, sizeY, color, emittance);
    }

    @Override
    public Light turned(double angle)
    {
        return new Light(id, name, kind, window, position, Orientation.normalized(yaw + angle),
            sizeX, sizeY, color, emittance);
    }
}
