package vsdk.toolkit.common.memoryManagement;

import java.nio.ByteBuffer;

/**
`ArrayAllocator` over the ordinary heap: each call allocates a new array,
filled with zeros. Stateless, so one instance serves every object and
thread.
*/
public final class HeapArrayAllocator implements ArrayAllocator {
    /// OWN: the only allocator of this class, without state; lives as long as the program.
    private static final HeapArrayAllocator INSTANCE = new HeapArrayAllocator();

    private HeapArrayAllocator()
    {
    }

    /** @return the instance shared by every object (it has no state) */
    /// BORROW (return): static object of the class; valid during the whole program.
    public static HeapArrayAllocator getInstance()
    {
        return INSTANCE;
    }

    @Override
    public double[] allocateFloat64(int length)
    {
        return new double[length];
    }

    @Override
    public float[] allocateFloat32(int length)
    {
        return new float[length];
    }

    @Override
    public int[] allocateInt32(int length)
    {
        return new int[length];
    }

    @Override
    public byte[] allocateUint8(int length)
    {
        return new byte[length];
    }

    @Override
    public int[] allocateUint32(int length)
    {
        return new int[length];
    }

    @Override
    public ByteBuffer allocateUint8Buffer(int length)
    {
        return ByteBuffer.allocateDirect(length);
    }
}
