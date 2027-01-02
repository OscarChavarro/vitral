package interiors.store;

import java.util.SortedMap;
import java.util.TreeMap;

/**
With what each derived file of an environment was made.

@param files with the name of each one
*/
record Manifest(SortedMap<String, Entry> files)
{
    /**
    @param hash of the file
    @param inputs the hash of each thing that it was made from
    @param tools the version of each thing that made it
    */
    record Entry(String hash, SortedMap<String, String> inputs, SortedMap<String, String> tools)
    {
    }

    Manifest
    {
        files = files == null ? new TreeMap<>() : new TreeMap<>(files);
    }

    static Manifest empty()
    {
        return new Manifest(null);
    }
}
