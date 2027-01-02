package interiors.store;

import interiors.io.JsonFormat;
import interiors.model.Environment;
import interiors.rules.InvalidCommandException;
import interiors.store.StoreException.Reason;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.channels.FileChannel;
import java.nio.charset.CharacterCodingException;
import java.nio.charset.StandardCharsets;
import java.nio.file.DirectoryIteratorException;
import java.nio.file.DirectoryStream;
import java.nio.file.Files;
import java.nio.file.NoSuchFileException;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.nio.file.StandardOpenOption;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.HexFormat;
import java.util.List;
import java.util.Optional;
import java.util.regex.Pattern;

/**
The folder of the environments, with one folder for each one. Nothing here deletes an environment: that is
done in the folder, by the user.
*/
public final class EnvironmentStore
{
    static final String DESCRIPTION = "environment.json";
    private static final Pattern NAME = Pattern.compile("[A-Za-z0-9_-]{1,64}");

    private final Path root;

    /** @param root it is made when it does not exist */
    public EnvironmentStore(Path root)
    {
        this.root = root.toAbsolutePath().normalize();
        try {
            Files.createDirectories(this.root);
        }
        catch ( IOException e ) {
            throw new StoreException(Reason.NOT_SAVED, "The folder " + this.root + " cannot be made", e);
        }
    }

    public List<EnvironmentEntry> list()
    {
        List<EnvironmentEntry> entries = new ArrayList<>();
        try ( DirectoryStream<Path> folders = Files.newDirectoryStream(root) ) {
            for ( Path folder : folders ) {
                String name = folder.getFileName().toString();
                Path description = folder.resolve(DESCRIPTION);
                if ( NAME.matcher(name).matches() && Files.isRegularFile(description) ) {
                    entries.add(new EnvironmentEntry(
                        name, Files.getLastModifiedTime(description).toInstant().toString()));
                }
            }
        }
        catch ( IOException | DirectoryIteratorException e ) {
            throw new StoreException(Reason.NOT_READ, "The folder " + root + " cannot be read", e);
        }
        entries.sort(Comparator.comparing(EnvironmentEntry::name));
        return entries;
    }

    /** Makes an environment without elements */
    public synchronized void create(String name)
    {
        Path folder = folderOf(name);
        if ( Files.exists(folder.resolve(DESCRIPTION)) ) {
            throw new StoreException(Reason.ALREADY_EXISTS, "There is an environment " + name);
        }
        try {
            Files.createDirectories(folder);
        }
        catch ( IOException e ) {
            throw new StoreException(Reason.NOT_SAVED, "The folder of " + name + " cannot be made", e);
        }
        save(name, Environment.empty(name));
    }

    public Environment read(String name)
    {
        return parse(name, readDescription(name));
    }

    byte[] readDescription(String name)
    {
        return readFile(name, DESCRIPTION).orElseThrow(
            () -> new StoreException(Reason.UNKNOWN, "There is no environment " + name));
    }

    static Environment parse(String name, byte[] description)
    {
        try {
            return JsonFormat.readEnvironment(
                StandardCharsets.UTF_8.newDecoder().decode(ByteBuffer.wrap(description)).toString());
        }
        catch ( InvalidCommandException | CharacterCodingException e ) {
            throw new StoreException(Reason.DAMAGED,
                "The description of " + name + " is damaged: " + e.getMessage(), e);
        }
    }

    /** Saves the whole description, or leaves the one that there was */
    public void save(String name, Environment environment)
    {
        writeFile(name, DESCRIPTION, JsonFormat.write(environment).getBytes(StandardCharsets.UTF_8));
    }

    /** @return the content of a file of an environment, or none when it is not there */
    Optional<byte[]> readFile(String name, String file)
    {
        try {
            return Optional.of(Files.readAllBytes(folderOf(name).resolve(file)));
        }
        catch ( NoSuchFileException e ) {
            return Optional.empty();
        }
        catch ( IOException e ) {
            throw new StoreException(Reason.NOT_READ, file + " of " + name + " cannot be read", e);
        }
    }

    /** Writes a whole file of an environment, or leaves the one that there was */
    void writeFile(String name, String file, byte[] content)
    {
        Path folder = folderOf(name);
        Path unfinished = folder.resolve("." + file + ".new");
        try {
            try ( FileChannel channel = FileChannel.open(unfinished, StandardOpenOption.CREATE,
                      StandardOpenOption.WRITE, StandardOpenOption.TRUNCATE_EXISTING) ) {
                ByteBuffer rest = ByteBuffer.wrap(content);
                while ( rest.hasRemaining() ) {
                    channel.write(rest);
                }
                // The name must not arrive to the disk before the content
                channel.force(true);
            }
            Files.move(unfinished, folder.resolve(file),
                StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING);
        }
        catch ( IOException e ) {
            throw new StoreException(Reason.NOT_SAVED,
                file + " of " + name + " cannot be saved, and it did not change", e);
        }
    }

    /** @return the SHA-256 of a content, in hexadecimal */
    static String hashOf(byte[] content)
    {
        try {
            return HexFormat.of().formatHex(MessageDigest.getInstance("SHA-256").digest(content));
        }
        catch ( NoSuchAlgorithmException e ) {
            // Every Java has it
            throw new IllegalStateException(e);
        }
    }

    FileStamp stampOf(String name)
    {
        try {
            return FileStamp.of(folderOf(name).resolve(DESCRIPTION));
        }
        catch ( NoSuchFileException e ) {
            throw new StoreException(Reason.UNKNOWN, "There is no environment " + name, e);
        }
        catch ( IOException e ) {
            throw new StoreException(Reason.NOT_READ, "The description of " + name + " cannot be read", e);
        }
    }

    /** @return none when the file is not there */
    Optional<FileStamp> findStamp(String name, String file)
    {
        try {
            return Optional.of(FileStamp.of(folderOf(name).resolve(file)));
        }
        catch ( NoSuchFileException e ) {
            return Optional.empty();
        }
        catch ( IOException e ) {
            throw new StoreException(Reason.NOT_READ, file + " of " + name + " cannot be read", e);
        }
    }

    private Path folderOf(String name)
    {
        checkName(name);
        return root.resolve(name);
    }

    static void checkName(String name)
    {
        if ( name == null || !NAME.matcher(name).matches() ) {
            throw new StoreException(Reason.WRONG_NAME,
                "The name of an environment has 1 to 64 letters, digits, - and _");
        }
    }
}
