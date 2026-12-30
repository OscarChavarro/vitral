use crate::java::lang::IllegalArgumentException;
use crate::java::util::{ArrayList, Comparator};

const MIN_MERGE: i64 = 32;
const MIN_GALLOP: i64 = 7;
// Enough for 2^31 elements, as in Java
const MAX_RUNS: usize = 49;

/// Port of `java.util.TimSort` of the JDK (internal to `ArrayList.sort` and
/// `Arrays.sort`, as in Java): a stable merge sort that takes advantage of the
/// parts already sorted.
///
/// It makes the same comparisons as Java, in the same order, so that also a
/// comparator that is not consistent (some of Vitral have equal elements that do
/// not compare as equal) gives the order of a Java program.
///
/// Rust port note: it sorts the places of the elements, and at the end it moves each
/// element once. So they are not copied, and when the sort ends with an error they
/// are as at the start.
pub struct TimSort<'a, T, C> {
    /// Elements to sort, in their first order.
    elementsRef: &'a [T],
    comparatorRef: &'a C,
    /// The array that is sorted: the place in `elementsRef` of each element.
    a: ArrayList<usize>,
    minGallop: i64,
    /// Workspace of the merges.
    tmp: ArrayList<usize>,
    stackSize: usize,
    runBase: [i64; MAX_RUNS],
    runLen: [i64; MAX_RUNS],
}

/// The shortest run for `n` elements, so that the number of runs is a power
/// of two or a little less.
fn minRunLength(mut n: i64) -> i64 {
    let mut r = 0;
    while n >= MIN_MERGE {
        r |= n & 1;
        n >>= 1;
    }
    n + r
}

/// Moves the elements to the places that the sort gave. `places`: for each index, the
/// one that its element has now.
fn moveElements<T>(elements: &mut [T], mut places: ArrayList<usize>) {
    let places = places._asMutSlice();
    for start in 0..places.len() {
        // The elements that change places among them, each one with the next
        let mut current = start;
        while places[current] != start {
            let next = places[current];
            elements.swap(current, next);
            places[current] = current;
            current = next;
        }
        places[current] = current;
    }
}

impl<'a, T, C: Comparator<T>> TimSort<'a, T, C> {
    /// Sorts the elements. An error when a comparator that is not consistent makes
    /// the merge impossible, as in Java.
    pub fn sort(elements: &mut [T], comparator: &C) -> Result<(), IllegalArgumentException> {
        if elements.len() < 2 {
            return Ok(());
        }
        let places = TimSort::new(elements, comparator).sortPlaces()?;
        moveElements(elements, places);
        Ok(())
    }

    fn new(elementsRef: &'a [T], comparatorRef: &'a C) -> TimSort<'a, T, C> {
        TimSort {
            elementsRef,
            comparatorRef,
            a: (0..elementsRef.len()).collect(),
            minGallop: MIN_GALLOP,
            tmp: ArrayList::new(),
            stackSize: 0,
            runBase: [0; MAX_RUNS],
            runLen: [0; MAX_RUNS],
        }
    }

    fn sortPlaces(mut self) -> Result<ArrayList<usize>, IllegalArgumentException> {
        let mut lo = 0;
        let hi = self.a.size();
        let mut remaining = hi;
        if remaining < MIN_MERGE {
            // Short: without merges
            let first = self.countRunAndMakeAscending(lo, hi);
            self.binarySort(lo, hi, lo + first);
            return Ok(self.a);
        }
        let minRun = minRunLength(remaining);
        while remaining != 0 {
            let mut length = self.countRunAndMakeAscending(lo, hi);
            if length < minRun {
                // A short run is extended up to `minRun` elements
                let forced = remaining.min(minRun);
                self.binarySort(lo, lo + forced, lo + length);
                length = forced;
            }
            self.pushRun(lo, length);
            self.mergeCollapse()?;
            lo += length;
            remaining -= length;
        }
        self.mergeForceCollapse()?;
        Ok(self.a)
    }

    /// `compare(p, q) < 0`, for the elements in two places.
    fn isBefore(&self, p: usize, q: usize) -> bool {
        self.comparatorRef
            ._goesBefore(&self.elementsRef[p], &self.elementsRef[q])
    }

    /// `compare(p, q) > 0`, for the elements in two places.
    fn isAfter(&self, p: usize, q: usize) -> bool {
        self.comparatorRef.compare(&self.elementsRef[p], &self.elementsRef[q]) > 0
    }

    /// Sorts by insertion the elements, of which the ones before `start` are sorted.
    fn binarySort(&mut self, lo: i64, hi: i64, mut start: i64) {
        if start == lo {
            start += 1;
        }
        while start < hi {
            let pivot = self.a[start];
            let mut left = lo;
            let mut right = start;
            while left < right {
                let middle = left + (right - left) / 2;
                if self.isBefore(pivot, self.a[middle]) {
                    right = middle;
                } else {
                    left = middle + 1;
                }
            }
            self.copyInside(left, left + 1, start - left);
            self.a[left] = pivot;
            start += 1;
        }
    }

    /// The length of the sorted run that starts at `lo`; one in strict
    /// descending order is reversed.
    fn countRunAndMakeAscending(&mut self, lo: i64, hi: i64) -> i64 {
        let mut runHi = lo + 1;
        if runHi == hi {
            return 1;
        }
        if self.isBefore(self.a[runHi], self.a[lo]) {
            runHi += 1;
            while runHi < hi && self.isBefore(self.a[runHi], self.a[runHi - 1]) {
                runHi += 1;
            }
            self.a._asMutSlice()[lo as usize..runHi as usize].reverse();
        } else {
            runHi += 1;
            while runHi < hi && !self.isBefore(self.a[runHi], self.a[runHi - 1]) {
                runHi += 1;
            }
        }
        runHi - lo
    }

    fn pushRun(&mut self, base: i64, length: i64) {
        self.runBase[self.stackSize] = base;
        self.runLen[self.stackSize] = length;
        self.stackSize += 1;
    }

    /// Merges the last runs until each one is longer than the next two together.
    fn mergeCollapse(&mut self) -> Result<(), IllegalArgumentException> {
        while self.stackSize > 1 {
            let mut n = self.stackSize - 2;
            let runLen = &self.runLen;
            if (n > 0 && runLen[n - 1] <= runLen[n] + runLen[n + 1])
                || (n > 1 && runLen[n - 2] <= runLen[n] + runLen[n - 1])
            {
                if runLen[n - 1] < runLen[n + 1] {
                    n -= 1;
                }
            } else if runLen[n] > runLen[n + 1] {
                return Ok(());
            }
            self.mergeAt(n)?;
        }
        Ok(())
    }

    fn mergeForceCollapse(&mut self) -> Result<(), IllegalArgumentException> {
        while self.stackSize > 1 {
            let mut n = self.stackSize - 2;
            if n > 0 && self.runLen[n - 1] < self.runLen[n + 1] {
                n -= 1;
            }
            self.mergeAt(n)?;
        }
        Ok(())
    }

    /// Merges the runs `i` and `i + 1`, which are neighbors.
    fn mergeAt(&mut self, i: usize) -> Result<(), IllegalArgumentException> {
        let mut base1 = self.runBase[i];
        let mut len1 = self.runLen[i];
        let base2 = self.runBase[i + 1];
        let mut len2 = self.runLen[i + 1];
        self.runLen[i] = len1 + len2;
        if i + 3 == self.stackSize {
            self.runBase[i + 1] = self.runBase[i + 2];
            self.runLen[i + 1] = self.runLen[i + 2];
        }
        self.stackSize -= 1;

        // The start of the first run and the end of the second one that are
        // already in their place do not take part
        let inPlace = self.gallopRight(self.a[base2], &self.a, base1, len1, 0);
        base1 += inPlace;
        len1 -= inPlace;
        if len1 == 0 {
            return Ok(());
        }
        len2 = self.gallopLeft(self.a[base1 + len1 - 1], &self.a, base2, len2, len2 - 1);
        if len2 == 0 {
            return Ok(());
        }
        if len1 <= len2 {
            self.mergeLo(base1, len1, base2, len2)
        } else {
            self.mergeHi(base1, len1, base2, len2)
        }
    }

    /// The place of the key in the `len` sorted elements from `base` on, before the
    /// equal ones. `hint`: index where the search starts, near the result.
    fn gallopLeft(&self, key: usize, places: &ArrayList<usize>, base: i64, len: i64, hint: i64) -> i64 {
        let isAfter = |index: i64| self.isAfter(key, places[base + index]);
        let mut last = 0;
        let mut offset = 1;
        if isAfter(hint) {
            let longest = len - hint;
            while offset < longest && isAfter(hint + offset) {
                last = offset;
                offset = offset * 2 + 1;
            }
            offset = offset.min(longest);
            last += hint;
            offset += hint;
        } else {
            let longest = hint + 1;
            while offset < longest && !isAfter(hint - offset) {
                last = offset;
                offset = offset * 2 + 1;
            }
            offset = offset.min(longest);
            (last, offset) = (hint - offset, hint - last);
        }
        last += 1;
        while last < offset {
            let middle = last + (offset - last) / 2;
            if isAfter(middle) {
                last = middle + 1;
            } else {
                offset = middle;
            }
        }
        offset
    }

    /// As `gallopLeft`, but the place is after the equal elements.
    fn gallopRight(&self, key: usize, places: &ArrayList<usize>, base: i64, len: i64, hint: i64) -> i64 {
        let isBefore = |index: i64| self.isBefore(key, places[base + index]);
        let mut last = 0;
        let mut offset = 1;
        if isBefore(hint) {
            let longest = hint + 1;
            while offset < longest && isBefore(hint - offset) {
                last = offset;
                offset = offset * 2 + 1;
            }
            offset = offset.min(longest);
            (last, offset) = (hint - offset, hint - last);
        } else {
            let longest = len - hint;
            while offset < longest && !isBefore(hint + offset) {
                last = offset;
                offset = offset * 2 + 1;
            }
            offset = offset.min(longest);
            last += hint;
            offset += hint;
        }
        last += 1;
        while last < offset {
            let middle = last + (offset - last) / 2;
            if isBefore(middle) {
                offset = middle;
            } else {
                last = middle + 1;
            }
        }
        offset
    }

    /// Merges two neighbor runs, the first one not longer than the second, from their
    /// start on.
    fn mergeLo(
        &mut self,
        base1: i64,
        mut len1: i64,
        base2: i64,
        mut len2: i64,
    ) -> Result<(), IllegalArgumentException> {
        self.copyToWorkspace(base1, len1);
        let mut cursor1 = 0;
        let mut cursor2 = base2;
        let mut dest = base1;

        self.a[dest] = self.a[cursor2];
        dest += 1;
        cursor2 += 1;
        len2 -= 1;
        if len2 == 0 {
            self.copyFromWorkspace(cursor1, dest, len1);
            return Ok(());
        }
        if len1 == 1 {
            self.copyInside(cursor2, dest, len2);
            self.a[dest + len2] = self.tmp[cursor1];
            return Ok(());
        }

        let mut gallop = self.minGallop;
        'merge: loop {
            // Elements that each run gave in a row
            let mut count1 = 0;
            let mut count2 = 0;
            while (count1 | count2) < gallop {
                if self.isBefore(self.a[cursor2], self.tmp[cursor1]) {
                    self.a[dest] = self.a[cursor2];
                    dest += 1;
                    cursor2 += 1;
                    count2 += 1;
                    count1 = 0;
                    len2 -= 1;
                    if len2 == 0 {
                        break 'merge;
                    }
                } else {
                    self.a[dest] = self.tmp[cursor1];
                    dest += 1;
                    cursor1 += 1;
                    count1 += 1;
                    count2 = 0;
                    len1 -= 1;
                    if len1 == 1 {
                        break 'merge;
                    }
                }
            }

            // One of them wins: searches for the end of its part
            loop {
                count1 = self.gallopRight(self.a[cursor2], &self.tmp, cursor1, len1, 0);
                if count1 != 0 {
                    self.copyFromWorkspace(cursor1, dest, count1);
                    dest += count1;
                    cursor1 += count1;
                    len1 -= count1;
                    if len1 <= 1 {
                        break 'merge;
                    }
                }
                self.a[dest] = self.a[cursor2];
                dest += 1;
                cursor2 += 1;
                len2 -= 1;
                if len2 == 0 {
                    break 'merge;
                }
                count2 = self.gallopLeft(self.tmp[cursor1], &self.a, cursor2, len2, 0);
                if count2 != 0 {
                    self.copyInside(cursor2, dest, count2);
                    dest += count2;
                    cursor2 += count2;
                    len2 -= count2;
                    if len2 == 0 {
                        break 'merge;
                    }
                }
                self.a[dest] = self.tmp[cursor1];
                dest += 1;
                cursor1 += 1;
                len1 -= 1;
                if len1 == 1 {
                    break 'merge;
                }
                gallop -= 1;
                if count1 < MIN_GALLOP && count2 < MIN_GALLOP {
                    break;
                }
            }
            gallop = gallop.max(0) + 2;
        }
        self.minGallop = gallop.max(1);

        if len1 == 1 {
            self.copyInside(cursor2, dest, len2);
            self.a[dest + len2] = self.tmp[cursor1];
        } else if len1 == 0 {
            return Err(wrongComparator());
        } else {
            self.copyFromWorkspace(cursor1, dest, len1);
        }
        Ok(())
    }

    /// Merges two neighbor runs, the first one longer than the second, from their end
    /// back.
    fn mergeHi(
        &mut self,
        base1: i64,
        mut len1: i64,
        base2: i64,
        mut len2: i64,
    ) -> Result<(), IllegalArgumentException> {
        self.copyToWorkspace(base2, len2);
        let mut cursor1 = base1 + len1 - 1;
        let mut cursor2 = len2 - 1;
        let mut dest = base2 + len2 - 1;

        self.a[dest] = self.a[cursor1];
        dest -= 1;
        cursor1 -= 1;
        len1 -= 1;
        if len1 == 0 {
            self.copyFromWorkspace(0, dest - (len2 - 1), len2);
            return Ok(());
        }
        if len2 == 1 {
            dest -= len1;
            cursor1 -= len1;
            self.copyInside(cursor1 + 1, dest + 1, len1);
            self.a[dest] = self.tmp[cursor2];
            return Ok(());
        }

        let mut gallop = self.minGallop;
        'merge: loop {
            // Elements that each run gave in a row
            let mut count1 = 0;
            let mut count2 = 0;
            while (count1 | count2) < gallop {
                if self.isBefore(self.tmp[cursor2], self.a[cursor1]) {
                    self.a[dest] = self.a[cursor1];
                    dest -= 1;
                    cursor1 -= 1;
                    count1 += 1;
                    count2 = 0;
                    len1 -= 1;
                    if len1 == 0 {
                        break 'merge;
                    }
                } else {
                    self.a[dest] = self.tmp[cursor2];
                    dest -= 1;
                    cursor2 -= 1;
                    count2 += 1;
                    count1 = 0;
                    len2 -= 1;
                    if len2 == 1 {
                        break 'merge;
                    }
                }
            }

            // One of them wins: searches for the end of its part
            loop {
                count1 = len1 - self.gallopRight(self.tmp[cursor2], &self.a, base1, len1, len1 - 1);
                if count1 != 0 {
                    dest -= count1;
                    cursor1 -= count1;
                    len1 -= count1;
                    self.copyInside(cursor1 + 1, dest + 1, count1);
                    if len1 == 0 {
                        break 'merge;
                    }
                }
                self.a[dest] = self.tmp[cursor2];
                dest -= 1;
                cursor2 -= 1;
                len2 -= 1;
                if len2 == 1 {
                    break 'merge;
                }
                count2 = len2 - self.gallopLeft(self.a[cursor1], &self.tmp, 0, len2, len2 - 1);
                if count2 != 0 {
                    dest -= count2;
                    cursor2 -= count2;
                    len2 -= count2;
                    self.copyFromWorkspace(cursor2 + 1, dest + 1, count2);
                    if len2 <= 1 {
                        break 'merge;
                    }
                }
                self.a[dest] = self.a[cursor1];
                dest -= 1;
                cursor1 -= 1;
                len1 -= 1;
                if len1 == 0 {
                    break 'merge;
                }
                gallop -= 1;
                if count1 < MIN_GALLOP && count2 < MIN_GALLOP {
                    break;
                }
            }
            gallop = gallop.max(0) + 2;
        }
        self.minGallop = gallop.max(1);

        if len2 == 1 {
            dest -= len1;
            cursor1 -= len1;
            self.copyInside(cursor1 + 1, dest + 1, len1);
            self.a[dest] = self.tmp[cursor2];
        } else if len2 == 0 {
            return Err(wrongComparator());
        } else {
            self.copyFromWorkspace(0, dest - (len2 - 1), len2);
        }
        Ok(())
    }

    /// Copies a part of the array to another place of it, which may have elements in
    /// common.
    fn copyInside(&mut self, source: i64, target: i64, count: i64) {
        let source = source as usize;
        self.a
            ._asMutSlice()
            .copy_within(source..source + count as usize, target as usize);
    }

    /// Copies a part of the array to the start of the workspace.
    fn copyToWorkspace(&mut self, source: i64, count: i64) {
        self.tmp.clear();
        self.tmp.ensureCapacity(count);
        for i in source..source + count {
            self.tmp.add(self.a[i]);
        }
    }

    /// Copies a part of the workspace to the array.
    fn copyFromWorkspace(&mut self, source: i64, target: i64, count: i64) {
        let (source, target, count) = (source as usize, target as usize, count as usize);
        self.a._asMutSlice()[target..target + count].copy_from_slice(&self.tmp._asSlice()[source..source + count]);
    }
}

fn wrongComparator() -> IllegalArgumentException {
    IllegalArgumentException::new("Comparison method violates its general contract!")
}
