package vsdk.toolkit.io.image;

/**
Image geometry reported by the `NativeImageReader` native library, plus the
reference to the native reading context associated with it.

Note this class does not extend `FilePersistenceElement`: it is compiled stand
alone by the `pkgs/NativeImageReader` build to generate the JNI header, so
it must not depend on the rest of the toolkit.
*/
public class _NativeImageReaderWrapperHeaderInfo
{
    private long xSize;
    private long ySize;
    private long channels;

    /**
    Address of the native `_NativeImageReaderHeaderInfo` structure of the
    reading operation in progress, or 0 if no reading is pending. Only
    manipulated by the native library.
    */
    private long nativePointer;

    public long getXSize() {
        return xSize;
    }

    public long getYSize() {
        return ySize;
    }

    public long getChannels() {
        return channels;
    }

    public long getNativePointer() {
        return nativePointer;
    }
}
