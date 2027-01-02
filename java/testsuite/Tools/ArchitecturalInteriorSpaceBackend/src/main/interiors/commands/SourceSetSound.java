package interiors.commands;

import interiors.model.SoundSource;

/** @param sound path relative to the folder of sounds; null to leave the source without one */
public record SourceSetSound(String element, String sound) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        editor.put(editor.get(element, SoundSource.class, "a source of sound").withSound(sound));
    }
}
