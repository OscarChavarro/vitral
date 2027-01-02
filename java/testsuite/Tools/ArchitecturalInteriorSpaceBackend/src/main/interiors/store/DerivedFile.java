package interiors.store;

/**
A file that is made from an environment, and can be made again.

@param hash SHA-256 of its content, in hexadecimal
@param isStale whether the environment, or what makes the file, is not the one that it was made with
*/
public record DerivedFile(String file, String hash, boolean isStale)
{
}
