package vsdk.toolkit.mathCore.numericalAnalysis;

/**
FNV-1a 64-bit hash of a stream of values, by their bytes (offset basis
14695981039346656037, prime 1099511628211). The tests of the numerical
analysis classes compare long output streams against hashes of the output of
the implementation before its immutable redesign (RenderPark, 2026), so any
change of a single bit of output fails the test.

Port note: the bytes are those of the cpp values in memory on a
little-endian machine (x86-64), where the expected hashes were taken: a
double is hashed as its 8 IEEE 754 bytes, lowest first, an unsigned as 4
bytes and an unsigned long long as 8 bytes, lowest first. So the same
values give the same hashes as in cpp.
*/
public final class CharacterizationHash
{
    // 14695981039346656037, above Long.MAX_VALUE: written in hexadecimal
    private static final long FNV_OFFSET_BASIS = 0xcbf29ce484222325L;
    private static final long FNV_PRIME = 1099511628211L;

    private long hash;

    public CharacterizationHash()
    {
        hash = FNV_OFFSET_BASIS;
    }

    public void addDouble(double x)
    {
        addBytes(Double.doubleToRawLongBits(x), 8);
    }

    /** x is a cpp `unsigned` (32 bits) */
    public void addUnsigned(int x)
    {
        addBytes(Integer.toUnsignedLong(x), 4);
    }

    /** x is a cpp `unsigned long long` (64 bits) */
    public void addUnsignedLongLong(long x)
    {
        addBytes(x, 8);
    }

    public long getHash()
    {
        return hash;
    }

    /** Hashes the size lowest bytes of data, lowest first (little-endian) */
    private void addBytes(long data, int size)
    {
        for ( int i = 0; i < size; i++ ) {
            hash ^= (data >>> (8 * i)) & 0xffL;
            hash *= FNV_PRIME;
        }
    }
}
