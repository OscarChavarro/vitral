package vsdk.toolkit.common.dataStructures;

import java.io.Serial;
import java.util.Arrays;
import vsdk.toolkit.common.FundamentalEntity;

/**
 * The class RangedArray represents unidimensional arrays of objects of fixed size known at run time.
 * The range of the index is user defined.
 * An array can also be a view of a part of a Java array, that a caller has.
 * This functionality is useful to call methods expecting a ranged array.
 * It allows to carry the bounds inside the arrays.
 *
 * Examples:
 * <pre>
 * Item[] tab = new Item[100]; // an example with a Java array
 * RangedArray<Item> ttab = new RangedArray<>(tab, 0, 1, 100);
 * </pre>
 * Warning: Programs client of such a class must be independent of the range of the first element.
 * Then, a for loop must be written like this
 * <pre>
 * for ( int i = a.getLower(); i <= a.getUpper(); i++ )
 * </pre>
 *
 * Zero-based construction mode:
 * Use RangedArray(int size) or RangedArray(T[] data, int size) to create
 * a zero-based array (getLower()==0). In this mode at()/setAt() are the
 * preferred access path - they address elements directly without any offset subtraction.
 * Views do NOT own the memory.
 *
 * An array has references to its elements, and a copy of the array has the same ones: they should be immutable. The
 * elements of an array that is created without values are null; see filled().
 */
public class RangedArray<T> extends FundamentalEntity {
    /**
    With true, the indices and the sizes are checked, and a wrong one
    throws an exception. It is false because the check is a good part of the
    time of an access: this constant alone activates it.
    */
    public static final boolean CHECKED = false;

    @Serial
    private static final long serialVersionUID = 20270101L;

    private int lower = 1;
    private int length = 0;
    /** The elements are the `length` ones that start at `dataOffset`. */
    private T[] data = allocate(0);
    private int dataOffset = 0;
    /** Tells if the storage was created here; if not, it belongs to the caller. */
    private boolean owner = false;

    public RangedArray()
    {
    }

    public RangedArray(int lower, int upper)
    {
        this.lower = lower;
        length = getRangeSize(lower, upper);
        data = allocate(length);
        owner = length != 0;
    }

    /** View of the storage of the caller, which starts at the element `dataOffset`. */
    /// BORROW: `dataRef`: shared with the caller while this array uses it.
    public RangedArray(T[] dataRef, int dataOffset, int lower, int upper)
    {
        setStorage(dataRef, dataOffset, getRangeSize(lower, upper), lower, false);
    }

    /**
     * Zero-based constructor: creates size elements with lower bound 0.
     * Use at()/setAt() for optimal access (no offset subtraction).
     */
    public RangedArray(int size)
    {
        lower = 0;
        length = size;
        data = allocate(size);
        owner = size != 0;
    }

    /**
     * Zero-based view of an existing Java array of size elements.
     * Use at()/setAt() for optimal access (no offset subtraction).
     */
    /// BORROW: `dataRef`: shared with the caller while this array uses it.
    public RangedArray(T[] dataRef, int size)
    {
        setStorage(dataRef, 0, size, 0, false);
    }

    /** Copy constructor: the new array has its own storage, also if the other one is a view. */
    public RangedArray(RangedArray<T> other)
    {
        lower = other.lower;
        length = other.length;
        data = Arrays.copyOfRange(other.data, other.dataOffset, other.dataOffset + other.length);
        owner = length != 0;
    }

    /** @return an array whose elements are equal to the value */
    public static <T> RangedArray<T> filled(int lower, int upper, T value)
    {
        RangedArray<T> array = new RangedArray<>(lower, upper);
        array.init(value);
        return array;
    }

    /** Return the number of elements in the array. */
    public int size()
    {
        return length;
    }

    /** Return the number of elements in the array. */
    public int getLength()
    {
        return length;
    }

    /** Return true when the array is empty. */
    public boolean isEmpty()
    {
        return length == 0;
    }

    /** Return the inclusive lower bound. */
    public int getLower()
    {
        return lower;
    }

    /** Return the inclusive upper bound. */
    public int getUpper()
    {
        return lower + length - 1;
    }

    /** Return true when this array owns its storage. */
    public boolean isDeletable()
    {
        return owner;
    }

    /** Compute the number of elements in an inclusive integer range. */
    public static int getRangeSize(int lower, int upper)
    {
        return upper - lower + 1;
    }

    /** Initialise the items with value */
    public void init(T value)
    {
        for ( int index = 0; index < length; index++ ) {
            data[dataOffset + index] = value;
        }
    }

    /**
     * Replaces this array by a copy of other array.
     * Bounds and length are copied from other.
     * When this array is a view of external storage:
     *  - if other has the same length, values are copied in place into the
     *    external storage and ownership is unchanged;
     *  - if other has a different length, this array detaches from the
     *    external storage and creates a new one.
     * Use copyValues() to preserve this array's bounds.
     */
    public RangedArray<T> assign(RangedArray<T> other)
    {
        if ( other == this ) {
            return this;
        }
        if ( other.length == length ) {
            System.arraycopy(other.data, other.dataOffset, data, dataOffset, length);
            lower = other.lower;
            return this;
        }
        T[] newData = Arrays.copyOfRange(other.data, other.dataOffset, other.dataOffset + other.length);
        setStorage(newData, 0, other.length, other.lower, other.length != 0);
        return this;
    }

    /**
     * Copies values from other array without changing this array bounds.
     * This array should be pre-allocated and have the same length as other;
     * otherwise, when `CHECKED`, IllegalArgumentException is thrown.
     */
    public RangedArray<T> copyValues(RangedArray<T> other)
    {
        if ( other == this ) {
            return this;
        }
        if ( CHECKED && length != other.length ) {
            throw new IllegalArgumentException("RangedArray::copyValues");
        }
        System.arraycopy(other.data, other.dataOffset, data, dataOffset, Math.min(length, other.length));
        return this;
    }

    /**
     * Takes the storage and the bounds of other array, which becomes empty.
     */
    public RangedArray<T> move(RangedArray<T> other)
    {
        if ( other == this ) {
            return this;
        }
        setStorage(other.data, other.dataOffset, other.length, other.lower, other.owner);
        other.releaseStorage();
        return this;
    }

    /** @return first element */
    public T getFirst()
    {
        return data[dataOffset];
    }

    public void setFirst(T value)
    {
        data[dataOffset] = value;
    }

    /** @return last element */
    public T getLast()
    {
        return data[dataOffset + length - 1];
    }

    public void setLast(T value)
    {
        data[dataOffset + length - 1] = value;
    }

    public T getValue(int index)
    {
        return data[dataOffset + offsetOf(index, "RangedArray::getValue")];
    }

    public void setValue(int index, T value)
    {
        data[dataOffset + offsetOf(index, "RangedArray::setValue")] = value;
    }

    /**
     * 0-based access independent of getLower()/getUpper().
     * @param index 0-based index in [0, size()-1]
     */
    public T at(int index)
    {
        checkPosition(index, "RangedArray::at");
        return data[dataOffset + index];
    }

    /**
     * 0-based change independent of getLower()/getUpper().
     * @param index 0-based index in [0, size()-1]
     */
    public void setAt(int index, T value)
    {
        checkPosition(index, "RangedArray::at");
        data[dataOffset + index] = value;
    }

    /** Changes the lowest bound. Do not move data */
    public void updateLowerBound(int lower)
    {
        this.lower = lower;
    }

    /** Changes the upper bound. Do not move data */
    public void updateUpperBound(int upper)
    {
        lower = upper - length + 1;
    }

    /**
     * Resizes the array to specified bounds.
     * No new storage is created if the length of the array does not change; then
     * the existing values remain also if toCopyData is false.
     * @param lower new lower bound of array
     * @param upper new upper bound of array
     * @param toCopyData flag to copy existing data into new array
     */
    public void resize(int lower, int upper, boolean toCopyData)
    {
        resizeTo(getRangeSize(lower, upper), lower, toCopyData);
    }

    /**
     * Resizes the array to size elements, keeping the lower bound unchanged.
     * @param size new number of elements
     * @param toCopyData flag to copy existing data into new array
     */
    public void resize(int size, boolean toCopyData)
    {
        resizeTo(size, lower, toCopyData);
    }

    private void resizeTo(int newSize, int newLower, boolean toCopyData)
    {
        if ( newSize == length ) {
            lower = newLower;
            return;
        }
        T[] newData = allocate(newSize);
        if ( toCopyData ) {
            System.arraycopy(data, dataOffset, newData, 0, Math.min(newSize, length));
        }
        setStorage(newData, 0, newSize, newLower, newSize != 0);
    }

    @SuppressWarnings("unchecked")
    private static <T> T[] allocate(int size)
    {
        if ( size < 0 ) {
            throw new OutOfMemoryError("RangedArray::allocate");
        }
        return (T[])new Object[size];
    }

    private void setStorage(T[] newData, int newDataOffset, int newSize, int newLower, boolean newOwner)
    {
        data = newData;
        dataOffset = newDataOffset;
        length = newSize;
        lower = newLower;
        owner = newOwner;
    }

    private void releaseStorage()
    {
        setStorage(allocate(0), 0, 0, 1, false);
    }

    private int offsetOf(int index, String message)
    {
        int offset = index - lower;
        if ( CHECKED && (index < lower || offset < 0 || offset >= length) ) {
            throw new IndexOutOfBoundsException(message);
        }
        return offset;
    }

    private void checkPosition(int index, String message)
    {
        if ( CHECKED && (index < 0 || index >= length) ) {
            throw new IndexOutOfBoundsException(message);
        }
    }
}
