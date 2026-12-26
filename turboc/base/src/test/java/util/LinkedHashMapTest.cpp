#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/String.h"
#include "java/util/ConcurrentModificationException.h"
#include "java/util/LinkedHashMap.h"
#include "java/util/NoSuchElementException.h"

// The types of the tests: the macros do not take a comma inside a type
typedef LinkedHashMap<int, int> IntegerMap;
typedef LinkedHashMap<String, int> TextMap;
typedef LinkedHashMap<int, int *> PointerMap;

/** Key with the methods of a Java class; all of them are in the same bucket. */
class CollidingLinkedKey {
  private:
    int value;

  public:
    CollidingLinkedKey(): value(0) {}
    CollidingLinkedKey(int inValue): value(inValue) {}
    BOOLEAN equals(const CollidingLinkedKey &other) const { return value == other.value; }
};

/** Equality of two keys (see vsdkEquals in Objects.h) */
inline BOOLEAN
vsdkEquals(const CollidingLinkedKey &a, const CollidingLinkedKey &b)
{
    return a.equals(b);
}

/** Hash of a key (see vsdkHashCode in Objects.h) */
inline long
vsdkHashCode(const CollidingLinkedKey &)
{
    return 7;
}

static int aliveValues = 0;

/** Counts the objects that are alive. */
class CountedLinkedValue {
  public:
    CountedLinkedValue() { aliveValues++; }
    CountedLinkedValue(const CountedLinkedValue &) { aliveValues++; }
    ~CountedLinkedValue() { aliveValues--; }
    CountedLinkedValue &operator=(const CountedLinkedValue &) { return *this; }
};

/** The key by ten. */
class TimesTen : public Function<int, int> {
  public:
    int calls;

    TimesTen(): calls(0) {}
    virtual int apply(int value)
    {
        calls++;
        return value * 10;
    }
};

/** Changes the map that calls it. */
class MapChanger : public Function<int, int> {
  private:
    /// BORROW: map of the test; never deleted here.
    IntegerMap *mapRef;

  public:
    /// BORROW: `inMapRef`: map of the test; never deleted here.
    MapChanger(IntegerMap *inMapRef): mapRef(inMapRef) {}
    virtual int apply(int value)
    {
        mapRef->put(value + 1, 0);
        return value;
    }
};

/** Always null. */
class NullPointerMaker : public Function<int, int *> {
  public:
    virtual int *apply(int) { return NULL; }
};

TEST(LinkedHashMapTest, IteratesInTheOrderOfInsertion)
{
    LinkedHashMap<long, int> map;
    for ( int i = 0; i < 1000; i++ ) {
        map.put(((long)i * 7919L) % 100003L, i);
    }
    EXPECT_EQ(1000, map.size());
    int expected = 0;
    _LinkedEntryIterator<long, int> iterator = map.entrySet().iterator();
    while ( iterator.hasNext() ) {
        const _LinkedHashMapEntry<long, int> &entry = iterator.next();
        EXPECT_EQ(((long)expected * 7919L) % 100003L, entry.getKey());
        EXPECT_EQ(expected, entry.getValue());
        expected++;
    }
    EXPECT_EQ(1000, expected);
}

TEST(LinkedHashMapTest, PutOfAPresentKeyChangesTheValueAndKeepsThePlace)
{
    TextMap map;
    EXPECT_FALSE(map.put(String("a"), 1).isPresent());
    EXPECT_FALSE(map.put(String("b"), 2).isPresent());
    EXPECT_EQ(1, map.put(String("a"), 3).get());
    EXPECT_EQ(2, map.size());
    ASSERT_TRUE(map.get(String("a")) != NULL);
    EXPECT_EQ(3, *map.get(String("a")));
    _LinkedKeyIterator<String, int> iterator = map.keySet().iterator();
    EXPECT_STREQ("a", iterator.next().c_str());
}

TEST(LinkedHashMapTest, PutIfAbsentGivesThePreviousValueOrNull)
{
    TextMap map;
    EXPECT_TRUE(map.putIfAbsent(String("b"), 2) == NULL);
    ASSERT_TRUE(map.putIfAbsent(String("b"), 9) != NULL);
    EXPECT_EQ(2, *map.putIfAbsent(String("b"), 9));
    EXPECT_EQ(2, *map.get(String("b")));
    EXPECT_EQ(1, map.size());
}

// C++ port note: these compilers take no value as null (see _NullValue.h)
#if !defined(__TURBOC__) && !(defined(__GNUC__) && __GNUC__ < 3)
TEST(LinkedHashMapTest, PutIfAbsentReplacesANull)
{
    int number = 5;
    int *none = NULL;
    PointerMap map;
    EXPECT_TRUE(map.putIfAbsent(1, none) == NULL);
    EXPECT_TRUE(map.containsKey(1));
    EXPECT_TRUE(map.putIfAbsent(1, &number) == NULL);
    EXPECT_TRUE(*map.get(1) == &number);
    EXPECT_TRUE(*map.putIfAbsent(1, none) == &number);
    NullPointerMaker maker;
    EXPECT_TRUE(map.computeIfAbsent(2, maker) == NULL);
    EXPECT_FALSE(map.containsKey(2));
}
#endif

TEST(LinkedHashMapTest, ComputeIfAbsentGivesTheValueOfTheKey)
{
    IntegerMap map;
    TimesTen maker;
    EXPECT_EQ(30, *map.computeIfAbsent(3, maker));
    EXPECT_EQ(30, *map.computeIfAbsent(3, maker));
    EXPECT_EQ(1, maker.calls);
    MapChanger changer(&map);
    EXPECT_THROW(map.computeIfAbsent(4, changer), ConcurrentModificationException);
}

TEST(LinkedHashMapTest, NegativeCapacityThrows)
{
    EXPECT_THROW(IntegerMap map(-1), IllegalArgumentException);
    IntegerMap empty(0);
    empty.put(1, 2);
    EXPECT_EQ(2, *empty.get(1));
}

TEST(LinkedHashMapTest, IteratorFailsWhenTheMapChanges)
{
    IntegerMap map;
    map.put(1, 1);
    map.put(2, 2);
    map.put(3, 3);
    _LinkedKeyIterator<int, int> iterator = map.keySet().iterator();
    iterator.next();
    map.put(1, 5); // the structure does not change
    EXPECT_EQ(2, iterator.next());
    map.put(4, 4);
    EXPECT_TRUE(iterator.hasNext());
    EXPECT_THROW(iterator.next(), ConcurrentModificationException);
    EXPECT_THROW(iterator.remove(), ConcurrentModificationException);
    iterator = map.keySet().iterator();
    map.clear();
    EXPECT_THROW(iterator.next(), ConcurrentModificationException);
}

TEST(LinkedHashMapTest, EqualsAndHashCode)
{
    TextMap a;
    TextMap b;
    EXPECT_TRUE(a.equals(b));
    EXPECT_EQ(0, a.hashCode());
    a.put(String("a"), 1);
    a.put(String("b"), 2);
    b.put(String("b"), 2);
    EXPECT_FALSE(a.equals(b));
    b.put(String("a"), 1);
    EXPECT_TRUE(a.equals(b));
    EXPECT_EQ((97 ^ 1) + (98 ^ 2), a.hashCode());
    EXPECT_EQ(a.hashCode(), b.hashCode());
    b.put(String("a"), 3);
    EXPECT_FALSE(a.equals(b));
}

TEST(LinkedHashMapTest, RemovedKeyGoesToTheEndWhenItIsPutAgain)
{
    IntegerMap map;
    map.put(1, 1);
    map.put(2, 2);
    map.put(3, 3);
    EXPECT_TRUE(map.remove(1).isPresent());
    EXPECT_FALSE(map.remove(1).isPresent());
    map.put(1, 4);
    _LinkedKeyIterator<int, int> iterator = map.keySet().iterator();
    EXPECT_EQ(2, iterator.next());
    EXPECT_EQ(3, iterator.next());
    EXPECT_EQ(1, iterator.next());
    EXPECT_FALSE(iterator.hasNext());
    EXPECT_THROW(iterator.next(), NoSuchElementException);
}

TEST(LinkedHashMapTest, KeysOfTheSameBucket)
{
    LinkedHashMap<CollidingLinkedKey, int> map;
    int i;
    for ( i = 0; i < 50; i++ ) {
        map.put(CollidingLinkedKey(i), i);
    }
    for ( i = 0; i < 50; i += 2 ) {
        EXPECT_TRUE(map.remove(CollidingLinkedKey(i)).isPresent());
    }
    EXPECT_EQ(25, map.size());
    for ( i = 0; i < 50; i++ ) {
        EXPECT_EQ(i % 2, map.getOrDefault(CollidingLinkedKey(i), 0) % 2);
        EXPECT_EQ(i % 2 == 1, map.containsKey(CollidingLinkedKey(i)) != 0);
    }
}

TEST(LinkedHashMapTest, IteratorRemoves)
{
    IntegerMap map;
    for ( int i = 0; i < 10; i++ ) {
        map.put(i, i);
    }
    _LinkedEntryIterator<int, int> iterator = map.entrySet().iterator();
    EXPECT_THROW(iterator.remove(), IllegalStateException);
    while ( iterator.hasNext() ) {
        if ( iterator.next().getKey() % 3 != 0 ) {
            iterator.remove();
            EXPECT_THROW(iterator.remove(), IllegalStateException);
        }
    }
    EXPECT_EQ(4, map.size());
    EXPECT_TRUE(map.containsKey(9));
    EXPECT_FALSE(map.containsKey(8));
}

TEST(LinkedHashMapTest, ViewsFollowTheMapAndTheirValuesCanBeChanged)
{
    IntegerMap map;
    _LinkedValues<int, int> values = map.values();
    EXPECT_TRUE(values.isEmpty());
    map.put(4, 40);
    map.put(5, 50);
    EXPECT_EQ(2, values.size());
    int *addressRef = map.get(4);
    _LinkedValueIterator<int, int> iterator = values.iterator();
    iterator.next() = 41;
    EXPECT_EQ(41, *map.get(4));
    for ( int i = 100; i < 1000; i++ ) {
        map.put(i, i);
    }
    EXPECT_TRUE(map.get(4) == addressRef);
}

TEST(LinkedHashMapTest, Copies)
{
    IntegerMap map;
    for ( int i = 20; i > 0; i-- ) {
        map.put(i, i * i);
    }
    IntegerMap copy(map);
    map.clear();
    EXPECT_TRUE(map.isEmpty());
    EXPECT_EQ(20, copy.size());
    _LinkedKeyIterator<int, int> iterator = copy.keySet().iterator();
    EXPECT_EQ(20, iterator.next());
    map = copy;
    map.put(100, 1);
    EXPECT_EQ(20, copy.size());
    EXPECT_EQ(21, map.size());
    IntegerMap all;
    all.put(3, 0);
    all.putAll(copy);
    EXPECT_EQ(20, all.size());
    EXPECT_EQ(9, *all.get(3));
}

static void
fillAndRemoveCountedValues()
{
    LinkedHashMap<int, CountedLinkedValue> map;
    const CountedLinkedValue value;
    for ( int i = 0; i < 100; i++ ) {
        map.put(i, value);
    }
    EXPECT_EQ(101, aliveValues);
    map.remove(50);
    EXPECT_EQ(100, aliveValues);
    map.clear();
    EXPECT_EQ(1, aliveValues);
    map.put(1, value);
}

TEST(LinkedHashMapTest, ReleasesTheRemovedValues)
{
    fillAndRemoveCountedValues();
    EXPECT_EQ(0, aliveValues);
}

TEST(LinkedHashMapTest, NumbersAreComparedAsTheirBoxes)
{
    LinkedHashMap<double, int> map;
    const double zero = 0.0;
    const double nan = Double::NaN;
    map.put(zero, 1);
    EXPECT_FALSE(map.put(-zero, 2).isPresent());
    EXPECT_FALSE(map.put(nan, 3).isPresent());
    EXPECT_EQ(3, map.put(nan, 4).get());
    EXPECT_EQ(3, map.size());
}

VITRAL_TEST_MAIN()
