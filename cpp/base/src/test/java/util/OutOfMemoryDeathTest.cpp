#include <gtest/gtest.h>

#if defined(__linux__) && defined(VITRAL_WITH_ZLIB) && defined(VITRAL_WITH_POSIX_THREADS) && \
    !defined(__SANITIZE_ADDRESS__) && !defined(__SANITIZE_THREAD__)

#include <cstdlib>

#include <sys/resource.h>

#include "java/io/ByteArrayInputStream.h"
#include "java/lang/OutOfMemoryError.h"
#include "java/util/stream/IntStream.h"
#include "java/util/zip/GZIPInputStream.h"
#include "java/util/zip/Inflater.h"

/*
What the classes over the C library do when it has no memory. Each case runs in
a process of its own, whose memory can not grow. `gtest` runs the `DeathTest`
cases before the other ones, when the program has no threads yet.
*/

namespace {

/**
While it exists, the memory of this process can not grow, and its free pieces of
the given size or longer are taken.
*/
class ExhaustedMemory {
  private:
    struct Piece {
        /// OWN: released in the destructor of `ExhaustedMemory`.
        Piece *next;
    };

    struct rlimit previousLimit;
    /// OWN: chain of pieces; released in the destructor.
    Piece *pieces;

  public:
    explicit ExhaustedMemory(std::size_t smallestPiece) : previousLimit(), pieces(nullptr)
    {
        getrlimit(RLIMIT_AS, &previousLimit);
        struct rlimit limit = previousLimit;
        limit.rlim_cur = 1;
        setrlimit(RLIMIT_AS, &limit);
        for ( std::size_t size = 1 << 20; size >= smallestPiece; ) {
            Piece *piece = static_cast<Piece *>(std::malloc(size));
            if ( piece == nullptr ) {
                size /= 2;
                continue;
            }
            piece->next = pieces;
            pieces = piece;
        }
    }

    ~ExhaustedMemory()
    {
        setrlimit(RLIMIT_AS, &previousLimit);
        while ( pieces != nullptr ) {
            Piece *next = pieces->next;
            std::free(pieces);
            pieces = next;
        }
    }

    ExhaustedMemory(const ExhaustedMemory &) = delete;
    ExhaustedMemory &operator=(const ExhaustedMemory &) = delete;
};

/// @return true when the action throws `OutOfMemoryError` without memory
template <class F>
bool
isOutOfMemory(const F &action)
{
    // The state of zlib takes more
    const ExhaustedMemory exhausted(4096);
    try {
        action();
    }
    catch ( const java::OutOfMemoryError & ) {
        return true;
    }
    return false;
}

/// @return the sum of the numbers of a parallel loop when no thread can start
int
sumWithoutThreads()
{
    int sum = 0;
    // Less than the stack of a thread, that needs new memory
    const ExhaustedMemory exhausted(1 << 20);
    java::IntStream::range(0, 100).parallel().forEach([&sum](int number) { sum += number; });
    return sum;
}

// "hello world hello world" as Java's Deflater writes it, alone
const unsigned char RAW[] = {203, 72, 205, 201, 201, 87, 40, 207, 47, 202, 73, 81, 200, 64, 176, 1};

}

TEST(OutOfMemoryDeathTest, given_noMemory_when_constructingAnInflater_then_outOfMemoryError)
{
    java::ByteArrayInputStream source(RAW, 16);
    EXPECT_EXIT(std::exit(isOutOfMemory([]() { java::Inflater inflater; }) ? 0 : 1),
        ::testing::ExitedWithCode(0), "");
    EXPECT_EXIT(std::exit(isOutOfMemory([&source]() { java::InflaterInputStream input(&source); }) ? 0 : 1),
        ::testing::ExitedWithCode(0), "");
    EXPECT_EXIT(std::exit(isOutOfMemory([&source]() { java::GZIPInputStream input(&source, 16); }) ? 0 : 1),
        ::testing::ExitedWithCode(0), "");
}

TEST(OutOfMemoryDeathTest, given_noMemoryForTheWindow_when_inflating_then_outOfMemoryError)
{
    unsigned char result[4];
    java::Inflater inflater(true);
    java::Inflater other(true);
    inflater.setInput(RAW, 16);
    EXPECT_EXIT(std::exit(isOutOfMemory([&]() { inflater.inflate(result, 4); }) ? 0 : 1),
        ::testing::ExitedWithCode(0), "");
    EXPECT_EXIT(std::exit(isOutOfMemory([&]() { other.setDictionary(RAW, 16); }) ? 0 : 1),
        ::testing::ExitedWithCode(0), "");
}

TEST(OutOfMemoryDeathTest, given_noMemoryForThreads_when_aLoopIsParallel_then_theCallerDoesItAll)
{
    EXPECT_EXIT(std::exit(sumWithoutThreads() == 4950 && sumWithoutThreads() == 4950 ? 0 : 1),
        ::testing::ExitedWithCode(0), "");
}

#endif
