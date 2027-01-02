package interiors.model;

public record Microphone(String id, String name, Position position, Orientation orientation)
    implements PlacedElement
{
    @Override
    public Microphone withPosition(Position newPosition)
    {
        return new Microphone(id, name, newPosition, orientation);
    }

    public Microphone withOrientation(Orientation newOrientation)
    {
        return new Microphone(id, name, position, newOrientation);
    }

    @Override
    public Microphone turned(double angle)
    {
        return new Microphone(id, name, position, orientation.turned(angle));
    }
}
