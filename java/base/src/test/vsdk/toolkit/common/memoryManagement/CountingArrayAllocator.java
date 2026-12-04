package vsdk.toolkit.common.memoryManagement;

import java.nio.ByteBuffer;

/**
Support for the tests of the classes whose arrays can be moved to a given
allocator: it uses the heap, and remembers what it was asked for.
*/
public final class CountingArrayAllocator implements ArrayAllocator
{
    private int allocations;
    private int lastLength;

    /** @return the number of arrays created */
    public int getAllocations()
    {
        return allocations;
    }

    /** @return the number of elements of the last array */
    public int getLastLength()
    {
        return lastLength;
    }

    private int record(int length)
    {
        allocations++;
        lastLength = length;
        return length;
    }

    @Override
    public double[] allocateFloat64(int length)
    {
        return new double[record(length)];
    }

    @Override
    public float[] allocateFloat32(int length)
    {
        return new float[record(length)];
    }

    @Override
    public int[] allocateInt32(int length)
    {
        return new int[record(length)];
    }

    @Override
    public byte[] allocateUint8(int length)
    {
        return new byte[record(length)];
    }

    @Override
    public int[] allocateUint32(int length)
    {
        return new int[record(length)];
    }

    @Override
    public ByteBuffer allocateUint8Buffer(int length)
    {
        return ByteBuffer.allocateDirect(record(length));
    }
}
