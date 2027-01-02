package interiors.store;

import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import interiors.rules.SoundPath;
import java.io.IOException;
import java.io.UncheckedIOException;
import java.net.URI;
import java.net.URLDecoder;
import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.OptionalLong;
import java.util.Set;
import java.util.stream.Stream;

/** The folder of the sounds of the sources, which is only read. It may not exist: then no sound is there */
public final class SoundFolder
{
    private static final Set<String> EXTENSIONS =
        Set.of("wav", "mp3", "ogg", "oga", "opus", "flac", "m4a", "aac");
    private static final int LARGEST_LISTING = 100;

    private final Path root;

    /**
    What a folder has, or what was found in it.

    @param folders paths, as the ones of the sounds
    @param isCut whether there are more that are not here
    */
    public record Listing(List<String> folders, List<Item> sounds, boolean isCut)
    {
    }

    /**
    @param sound the path that a source takes
    @param name to be read
    @param size in bytes
    */
    public record Item(String sound, String name, long size)
    {
    }

    public SoundFolder(Path root)
    {
        this.root = root.toAbsolutePath();
    }

    /**
    @param sound the path of a file, as `SoundPath` says
    @return the bytes that it has, or none when it is not there
    */
    public OptionalLong findSize(String sound)
    {
        if ( !SoundPath.isRight(sound) ) {
            return OptionalLong.empty();
        }
        try {
            Path folder = root.toRealPath();
            Path file = placeOf(folder, sound).toRealPath();
            return file.startsWith(folder) && Files.isRegularFile(file) ?
                OptionalLong.of(Files.size(file)) : OptionalLong.empty();
        }
        catch ( IOException e ) {
            return OptionalLong.empty();
        }
    }

    /** Java can only name by its address a file whose name is not of the character set of the system */
    private static Path placeOf(Path folder, String sound)
    {
        String address = folder.toUri().getRawPath();
        String encoded = URLEncoder.encode(sound, StandardCharsets.ISO_8859_1).replace("+", "%20");
        return Path.of(URI.create("file://" + address + (address.endsWith("/") ? "" : "/") +
            encoded.replace("%2F", "/")));
    }

    /**
    @param folder the path of one, as `SoundPath` says; null for the whole folder of sounds
    @param text null for what is directly in the folder; or a part of the paths to look for, also in the folders inside
    @throws InvalidCommandException when there is no such folder
    */
    public Listing list(String folder, String text)
    {
        List<String> folders = new ArrayList<>();
        List<Item> sounds = new ArrayList<>();
        boolean isCut = false;
        try {
            Path top = root.toRealPath();
            Path start = folder == null || folder.isEmpty() ? top : checkedFolder(top, folder);
            String wanted = text == null ? null : text.toLowerCase(Locale.ROOT);
            // Links are not followed, so nothing is out of the folder and nothing is endless
            try ( Stream<Path> paths = Files.find(start, wanted == null ? 1 : Integer.MAX_VALUE,
                      (path, attributes) -> !path.equals(start) &&
                          (attributes.isDirectory() ? wanted == null : attributes.isRegularFile())) ) {
                for ( Path path : (Iterable<Path>)paths.sorted()::iterator ) {
                    String sound = nameOf(top, path);
                    String name = decoded(sound);
                    boolean isFolder = Files.isDirectory(path);
                    String extension = name.substring(name.lastIndexOf('.') + 1).toLowerCase(Locale.ROOT);
                    if ( !SoundPath.isRight(sound) || !isFolder && !EXTENSIONS.contains(extension) ||
                         wanted != null && !name.toLowerCase(Locale.ROOT).contains(wanted) ) {
                        continue;
                    }
                    if ( folders.size() + sounds.size() == LARGEST_LISTING ) {
                        isCut = true;
                        break;
                    }
                    if ( isFolder ) {
                        folders.add(sound);
                    }
                    else {
                        sounds.add(new Item(sound, name, Files.size(path)));
                    }
                }
            }
        }
        catch ( IOException | UncheckedIOException e ) {
            throw new StoreException(StoreException.Reason.NOT_READ, "The folder of sounds cannot be read", e);
        }
        return new Listing(folders, sounds, isCut);
    }

    private static Path checkedFolder(Path top, String folder) throws IOException
    {
        Path place = SoundPath.isRight(folder) ? placeOf(top, folder) : null;
        if ( place == null || !Files.isDirectory(place) || !place.toRealPath().startsWith(top) ) {
            throw new InvalidCommandException(Rule.MALFORMED, "There is no folder of sounds " + folder);
        }
        return place;
    }

    /** @return the path of a file under the folder, with one character for each byte */
    private static String nameOf(Path top, Path file)
    {
        String address = file.toUri().getRawPath().substring(top.toUri().getRawPath().length());
        String path = URLDecoder.decode(address.replace("+", "%2B"), StandardCharsets.ISO_8859_1);
        return path.endsWith("/") ? path.substring(0, path.length() - 1) : path;
    }

    /** @return the text of a path, when its bytes are UTF-8 */
    private static String decoded(String path)
    {
        byte[] bytes = path.getBytes(StandardCharsets.ISO_8859_1);
        String text = new String(bytes, StandardCharsets.UTF_8);
        return text.indexOf('\uFFFD') < 0 ? text : path;
    }
}
