package interiors.model;

/** @param sound path of its file, relative to the folder of sounds; null without a file */
public record SoundSource(String id, String name, Position position, Orientation orientation, String sound)
    implements PlacedElement
{
    @Override
    public SoundSource withPosition(Position newPosition)
    {
        return new SoundSource(id, name, newPosition, orientation, sound);
    }

    public SoundSource withOrientation(Orientation newOrientation)
    {
        return new SoundSource(id, name, position, newOrientation, sound);
    }

    @Override
    public SoundSource turned(double angle)
    {
        return new SoundSource(id, name, position, orientation.turned(angle), sound);
    }

    public SoundSource withSound(String newSound)
    {
        return new SoundSource(id, name, position, orientation, newSound);
    }
}
