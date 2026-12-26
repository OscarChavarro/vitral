#ifndef __JAVA_TIM_SORT_TXX__
#define __JAVA_TIM_SORT_TXX__

namespace java {

template <class T, class C>
void
TimSort<T, C>::sort(T *aRef, long lo, long hi, const C &comparator) {
    long remaining = hi - lo;
    if ( remaining < 2 ) {
        return;
    }
    TimSort<T, C> sorter(aRef, comparator);
    if ( remaining < MIN_MERGE ) {
        // Short: without merges
        const long first = sorter.countRunAndMakeAscending(lo, hi);
        sorter.binarySort(lo, hi, lo + first);
        return;
    }
    const long minRun = minRunLength(remaining);
    while ( remaining != 0 ) {
        long length = sorter.countRunAndMakeAscending(lo, hi);
        if ( length < minRun ) {
            // A short run is extended up to `minRun` elements
            const long forced = remaining <= minRun ? remaining : minRun;
            sorter.binarySort(lo, lo + forced, lo + length);
            length = forced;
        }
        sorter.pushRun(lo, length);
        sorter.mergeCollapse();
        lo += length;
        remaining -= length;
    }
    sorter.mergeForceCollapse();
}

/**
Sorts by insertion the elements, of which the ones before `start` are sorted.
*/
template <class T, class C>
void
TimSort<T, C>::binarySort(long lo, long hi, long start) {
    if ( start == lo ) {
        start++;
    }
    for ( ; start < hi; start++ ) {
        const T pivot = aRef[start];
        long left = lo;
        long right = start;
        while ( left < right ) {
            const long middle = left + (right - left) / 2;
            if ( isBefore(pivot, aRef[middle]) ) {
                right = middle;
            }
            else {
                left = middle + 1;
            }
        }
        copyBackward(aRef + left, aRef + left + 1, start - left);
        aRef[left] = pivot;
    }
}

/**
@return the length of the sorted run that starts at `lo`; one in strict
descending order is reversed
*/
template <class T, class C>
long
TimSort<T, C>::countRunAndMakeAscending(long lo, long hi) {
    long runHi = lo + 1;
    if ( runHi == hi ) {
        return 1;
    }
    if ( isBefore(aRef[runHi], aRef[lo]) ) {
        runHi++;
        while ( runHi < hi && isBefore(aRef[runHi], aRef[runHi - 1]) ) {
            runHi++;
        }
        long i = lo;
        long j = runHi - 1;
        while ( i < j ) {
            const T element = aRef[i];
            aRef[i++] = aRef[j];
            aRef[j--] = element;
        }
    }
    else {
        runHi++;
        while ( runHi < hi && !isBefore(aRef[runHi], aRef[runHi - 1]) ) {
            runHi++;
        }
    }
    return runHi - lo;
}

/**
@return the shortest run for `n` elements, so that the number of runs is a power
of two or a little less
*/
template <class T, class C>
long
TimSort<T, C>::minRunLength(long n) {
    long r = 0;
    while ( n >= MIN_MERGE ) {
        r |= n & 1;
        n >>= 1;
    }
    return n + r;
}

template <class T, class C>
void
TimSort<T, C>::pushRun(long base, long length) {
    runBase[stackSize] = base;
    runLen[stackSize] = length;
    stackSize++;
}

/**
Merges the last runs until each one is longer than the next two together.
*/
template <class T, class C>
void
TimSort<T, C>::mergeCollapse() {
    while ( stackSize > 1 ) {
        int n = stackSize - 2;
        if ( (n > 0 && runLen[n - 1] <= runLen[n] + runLen[n + 1]) ||
             (n > 1 && runLen[n - 2] <= runLen[n] + runLen[n - 1]) ) {
            if ( runLen[n - 1] < runLen[n + 1] ) {
                n--;
            }
        }
        else if ( runLen[n] > runLen[n + 1] ) {
            return;
        }
        mergeAt(n);
    }
}

template <class T, class C>
void
TimSort<T, C>::mergeForceCollapse() {
    while ( stackSize > 1 ) {
        int n = stackSize - 2;
        if ( n > 0 && runLen[n - 1] < runLen[n + 1] ) {
            n--;
        }
        mergeAt(n);
    }
}

/**
Merges the runs `i` and `i + 1`, which are neighbors.
*/
template <class T, class C>
void
TimSort<T, C>::mergeAt(int i) {
    long base1 = runBase[i];
    long len1 = runLen[i];
    const long base2 = runBase[i + 1];
    long len2 = runLen[i + 1];
    runLen[i] = len1 + len2;
    if ( i == stackSize - 3 ) {
        runBase[i + 1] = runBase[i + 2];
        runLen[i + 1] = runLen[i + 2];
    }
    stackSize--;

    // The start of the first run and the end of the second one that are
    // already in their place do not take part
    const long inPlace = gallopRight(aRef[base2], aRef + base1, len1, 0);
    base1 += inPlace;
    len1 -= inPlace;
    if ( len1 == 0 ) {
        return;
    }
    len2 = gallopLeft(aRef[base1 + len1 - 1], aRef + base2, len2, len2 - 1);
    if ( len2 == 0 ) {
        return;
    }
    if ( len1 <= len2 ) {
        mergeLo(base1, len1, base2, len2);
    }
    else {
        mergeHi(base1, len1, base2, len2);
    }
}

template <class T, class C>
void
TimSort<T, C>::ensureCapacity(long count) {
    if ( count > tmpCapacity ) {
        delete[] tmp;
        tmp = nullptr;
        tmpCapacity = 0;
        tmp = new T[count];
        tmpCapacity = count;
    }
}

/**
@param hint index where the search starts, near the result
@return the place of the key in the sorted elements, before the equal ones
*/
template <class T, class C>
long
TimSort<T, C>::gallopLeft(const T &key, const T *elementsRef, long len, long hint) const {
    long last = 0;
    long offset = 1;
    if ( isAfter(key, elementsRef[hint]) ) {
        const long longest = len - hint;
        while ( offset < longest && isAfter(key, elementsRef[hint + offset]) ) {
            last = offset;
            offset = offset * 2 + 1;
        }
        if ( offset > longest ) {
            offset = longest;
        }
        last += hint;
        offset += hint;
    }
    else {
        const long longest = hint + 1;
        while ( offset < longest && !isAfter(key, elementsRef[hint - offset]) ) {
            last = offset;
            offset = offset * 2 + 1;
        }
        if ( offset > longest ) {
            offset = longest;
        }
        const long nearest = last;
        last = hint - offset;
        offset = hint - nearest;
    }
    last++;
    while ( last < offset ) {
        const long middle = last + (offset - last) / 2;
        if ( isAfter(key, elementsRef[middle]) ) {
            last = middle + 1;
        }
        else {
            offset = middle;
        }
    }
    return offset;
}

/**
As `gallopLeft`, but the place is after the equal elements.
*/
template <class T, class C>
long
TimSort<T, C>::gallopRight(const T &key, const T *elementsRef, long len, long hint) const {
    long last = 0;
    long offset = 1;
    if ( isBefore(key, elementsRef[hint]) ) {
        const long longest = hint + 1;
        while ( offset < longest && isBefore(key, elementsRef[hint - offset]) ) {
            last = offset;
            offset = offset * 2 + 1;
        }
        if ( offset > longest ) {
            offset = longest;
        }
        const long nearest = last;
        last = hint - offset;
        offset = hint - nearest;
    }
    else {
        const long longest = len - hint;
        while ( offset < longest && !isBefore(key, elementsRef[hint + offset]) ) {
            last = offset;
            offset = offset * 2 + 1;
        }
        if ( offset > longest ) {
            offset = longest;
        }
        last += hint;
        offset += hint;
    }
    last++;
    while ( last < offset ) {
        const long middle = last + (offset - last) / 2;
        if ( isBefore(key, elementsRef[middle]) ) {
            offset = middle;
        }
        else {
            last = middle + 1;
        }
    }
    return offset;
}

/**
Merges two neighbor runs, the first one not longer than the second, from their
start on.
*/
template <class T, class C>
void
TimSort<T, C>::mergeLo(long base1, long len1, long base2, long len2) {
    ensureCapacity(len1);
    copyForward(aRef + base1, tmp, len1);
    long cursor1 = 0;
    long cursor2 = base2;
    long dest = base1;

    aRef[dest++] = aRef[cursor2++];
    len2--;
    if ( len2 == 0 ) {
        copyForward(tmp + cursor1, aRef + dest, len1);
        return;
    }
    if ( len1 == 1 ) {
        copyForward(aRef + cursor2, aRef + dest, len2);
        aRef[dest + len2] = tmp[cursor1];
        return;
    }

    long gallop = minGallop;
    bool ended = false;
    while ( !ended ) {
        // Elements that each run gave in a row
        long count1 = 0;
        long count2 = 0;
        do {
            if ( isBefore(aRef[cursor2], tmp[cursor1]) ) {
                aRef[dest++] = aRef[cursor2++];
                count2++;
                count1 = 0;
                len2--;
                ended = len2 == 0;
            }
            else {
                aRef[dest++] = tmp[cursor1++];
                count1++;
                count2 = 0;
                len1--;
                ended = len1 == 1;
            }
        } while ( !ended && (count1 | count2) < gallop );
        if ( ended ) {
            break;
        }

        // One of them wins: searches for the end of its part
        do {
            count1 = gallopRight(aRef[cursor2], tmp + cursor1, len1, 0);
            if ( count1 != 0 ) {
                copyForward(tmp + cursor1, aRef + dest, count1);
                dest += count1;
                cursor1 += count1;
                len1 -= count1;
                if ( len1 <= 1 ) {
                    ended = true;
                    break;
                }
            }
            aRef[dest++] = aRef[cursor2++];
            len2--;
            if ( len2 == 0 ) {
                ended = true;
                break;
            }
            count2 = gallopLeft(tmp[cursor1], aRef + cursor2, len2, 0);
            if ( count2 != 0 ) {
                copyForward(aRef + cursor2, aRef + dest, count2);
                dest += count2;
                cursor2 += count2;
                len2 -= count2;
                if ( len2 == 0 ) {
                    ended = true;
                    break;
                }
            }
            aRef[dest++] = tmp[cursor1++];
            len1--;
            if ( len1 == 1 ) {
                ended = true;
                break;
            }
            gallop--;
        } while ( count1 >= MIN_GALLOP || count2 >= MIN_GALLOP );
        if ( !ended ) {
            gallop = (gallop < 0 ? 0 : gallop) + 2;
        }
    }
    minGallop = gallop < 1 ? 1 : gallop;

    if ( len1 == 1 ) {
        copyForward(aRef + cursor2, aRef + dest, len2);
        aRef[dest + len2] = tmp[cursor1];
    }
    else if ( len1 == 0 ) {
        throw IllegalArgumentException("Comparison method violates its general contract!");
    }
    else {
        copyForward(tmp + cursor1, aRef + dest, len1);
    }
}

/**
Merges two neighbor runs, the first one longer than the second, from their end
back.
*/
template <class T, class C>
void
TimSort<T, C>::mergeHi(long base1, long len1, long base2, long len2) {
    ensureCapacity(len2);
    copyForward(aRef + base2, tmp, len2);
    long cursor1 = base1 + len1 - 1;
    long cursor2 = len2 - 1;
    long dest = base2 + len2 - 1;

    aRef[dest--] = aRef[cursor1--];
    len1--;
    if ( len1 == 0 ) {
        copyForward(tmp, aRef + (dest - (len2 - 1)), len2);
        return;
    }
    if ( len2 == 1 ) {
        dest -= len1;
        cursor1 -= len1;
        copyBackward(aRef + cursor1 + 1, aRef + dest + 1, len1);
        aRef[dest] = tmp[cursor2];
        return;
    }

    long gallop = minGallop;
    bool ended = false;
    while ( !ended ) {
        // Elements that each run gave in a row
        long count1 = 0;
        long count2 = 0;
        do {
            if ( isBefore(tmp[cursor2], aRef[cursor1]) ) {
                aRef[dest--] = aRef[cursor1--];
                count1++;
                count2 = 0;
                len1--;
                ended = len1 == 0;
            }
            else {
                aRef[dest--] = tmp[cursor2--];
                count2++;
                count1 = 0;
                len2--;
                ended = len2 == 1;
            }
        } while ( !ended && (count1 | count2) < gallop );
        if ( ended ) {
            break;
        }

        // One of them wins: searches for the end of its part
        do {
            count1 = len1 - gallopRight(tmp[cursor2], aRef + base1, len1, len1 - 1);
            if ( count1 != 0 ) {
                dest -= count1;
                cursor1 -= count1;
                len1 -= count1;
                copyBackward(aRef + cursor1 + 1, aRef + dest + 1, count1);
                if ( len1 == 0 ) {
                    ended = true;
                    break;
                }
            }
            aRef[dest--] = tmp[cursor2--];
            len2--;
            if ( len2 == 1 ) {
                ended = true;
                break;
            }
            count2 = len2 - gallopLeft(aRef[cursor1], tmp, len2, len2 - 1);
            if ( count2 != 0 ) {
                dest -= count2;
                cursor2 -= count2;
                len2 -= count2;
                copyForward(tmp + cursor2 + 1, aRef + dest + 1, count2);
                if ( len2 <= 1 ) {
                    ended = true;
                    break;
                }
            }
            aRef[dest--] = aRef[cursor1--];
            len1--;
            if ( len1 == 0 ) {
                ended = true;
                break;
            }
            gallop--;
        } while ( count1 >= MIN_GALLOP || count2 >= MIN_GALLOP );
        if ( !ended ) {
            gallop = (gallop < 0 ? 0 : gallop) + 2;
        }
    }
    minGallop = gallop < 1 ? 1 : gallop;

    if ( len2 == 1 ) {
        dest -= len1;
        cursor1 -= len1;
        copyBackward(aRef + cursor1 + 1, aRef + dest + 1, len1);
        aRef[dest] = tmp[cursor2];
    }
    else if ( len2 == 0 ) {
        throw IllegalArgumentException("Comparison method violates its general contract!");
    }
    else {
        copyForward(tmp, aRef + (dest - (len2 - 1)), len2);
    }
}

/**
Copies from the first element on: the target may be an earlier place of the
same array.
*/
template <class T, class C>
void
TimSort<T, C>::copyForward(const T *sourceRef, T *targetRef, long count) {
    for ( long i = 0; i < count; i++ ) {
        targetRef[i] = sourceRef[i];
    }
}

/**
Copies from the last element back: the target may be a later place of the same
array.
*/
template <class T, class C>
void
TimSort<T, C>::copyBackward(const T *sourceRef, T *targetRef, long count) {
    for ( long i = count - 1; i >= 0; i-- ) {
        targetRef[i] = sourceRef[i];
    }
}

}

#endif
