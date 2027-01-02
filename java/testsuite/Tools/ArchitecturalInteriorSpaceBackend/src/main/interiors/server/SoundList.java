package interiors.server;

import interiors.access.Visitor;
import interiors.model.SoundSource;
import java.util.List;
import java.util.OptionalLong;

/** The files of the sources of an environment */
record SoundList(List<Item> sounds)
{
    /**
    @param element the source
    @param sound the path of its file in the folder of sounds
    @param size in bytes; null when the file is not there
    */
    record Item(String element, String sound, boolean isFound, Long size)
    {
    }

    static SoundList of(Visitor visitor, String name)
    {
        return new SoundList(visitor.workspace().getState(name).environment().list(SoundSource.class).stream()
            .filter(source -> source.sound() != null).map(source -> itemOf(source, visitor)).toList());
    }

    private static Item itemOf(SoundSource source, Visitor visitor)
    {
        OptionalLong size = visitor.sounds().findSize(source.sound());
        return new Item(source.id(), source.sound(), size.isPresent(), size.isPresent() ? size.getAsLong() : null);
    }
}
