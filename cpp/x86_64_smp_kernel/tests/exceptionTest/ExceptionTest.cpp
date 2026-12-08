// exceptiontest: the self-test of C++ exception handling in vitralStdC++ (the unwinder of unwind.cpp and the
// personality routine and __cxa_* functions of cxa_runtime.cpp), written against the standard C++ runtime and
// pthreads only. The kernel compiles it like the programs that use exceptions (LIB_FLAGS) and runs it as the
// built-in program exceptiontest (ExceptionTestProgram.cpp). "exceptiontest uncaught" throws an exception no
// handler takes, to show what the terminate handler reports; "exceptiontest uncaughtPointer" does the same through
// std::rethrow_exception.
#include <exception>
#include <typeinfo>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

class ExceptionTestFailure {
public:
    explicit ExceptionTestFailure(int code) : code(code) {}
    int getCode() const { return code; }

private:
    int code;
};

class ExceptionTestBase {
public:
    explicit ExceptionTestBase(int value) : value(value) {}
    virtual ~ExceptionTestBase() {}
    int getValue() const { return value; }

private:
    int value;
};

class ExceptionTestDerived : public ExceptionTestBase {
public:
    explicit ExceptionTestDerived(int value) : ExceptionTestBase(value) {}
};

class ExceptionTestOther {
public:
    ExceptionTestOther() : tag(77) {}
    virtual ~ExceptionTestOther() {}
    int getTag() const { return tag; }

private:
    int tag;
};

// ExceptionTestBase reached at a non zero offset of the thrown object
class ExceptionTestMultiple : public ExceptionTestOther, public ExceptionTestDerived {
public:
    explicit ExceptionTestMultiple(int value) : ExceptionTestDerived(value) {}
};

class ExceptionTestReported : public std::exception {
public:
    const char *what() const noexcept override { return "thrown by exceptiontest uncaught"; }
};

class ExceptionTestCounted {
public:
    ExceptionTestCounted() { constructed++; }
    ExceptionTestCounted(const ExceptionTestCounted &) { constructed++; }
    ~ExceptionTestCounted() { destroyed++; }
    static int getConstructed() { return constructed; }
    static int getDestroyed() { return destroyed; }

private:
    static int constructed;
    static int destroyed;
};

int ExceptionTestCounted::constructed = 0;
int ExceptionTestCounted::destroyed = 0;

// Counts the frames unwound through and whether the destructor saw an exception in flight
class ExceptionTestGuard {
public:
    explicit ExceptionTestGuard(int *counter) : counter(counter) {}
    ~ExceptionTestGuard() {
        (*counter)++;
        if (std::uncaught_exception()) {
            unwinding++;
        }
    }
    static int getUnwinding() { return unwinding; }

private:
    int *counter;
    static int unwinding;
};

int ExceptionTestGuard::unwinding = 0;

class ExceptionTestResults {
public:
    ExceptionTestResults() : passed(0), failed(0) {}
    void check(bool condition, const char *name) {
        if (condition) {
            passed++;
        } else {
            failed++;
        }
        printf("%s %s\n", condition ? "PASS" : "FAIL", name);
    }
    int getPassed() const { return passed; }
    int getFailed() const { return failed; }

private:
    int passed;
    int failed;
};

[[noreturn]] static void __attribute__((noinline))
throwFailure(int code) {
    throw ExceptionTestFailure(code);
}

static int __attribute__((noinline))
recurse(int depth, int *guards) {
    ExceptionTestGuard guard(guards);
    if (depth == 0) {
        throwFailure(depth + 5);
    }
    return recurse(depth - 1, guards) + 1;
}

// Many arguments: on i386 some are pushed for the call, which the landing pad expects popped
static int __attribute__((noinline))
manyArguments(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j) {
    if (a + b + c + d + e + f + g + h + i + j > 0) {
        throw ExceptionTestDerived(a + j);
    }
    return 0;
}

static int __attribute__((noinline))
callsWithArguments(int seed) {
    int caught = 0;
    for (int k = 0; k < 3; k++) {
        try {
            manyArguments(seed, 2, 3, 4, 5, 6, 7, 8, 9, k);
        } catch (const ExceptionTestBase &base) {
            caught += base.getValue();
        }
    }
    return caught;
}

static bool
exactType() {
    try {
        throwFailure(42);
    } catch (const ExceptionTestFailure &failure) {
        return failure.getCode() == 42;
    }
    return false;
}

static bool
baseClass() {
    try {
        throw ExceptionTestDerived(7);
    } catch (const ExceptionTestBase &base) {
        return base.getValue() == 7;
    }
    return false;
}

static bool
baseAtOffset() {
    try {
        throw ExceptionTestMultiple(9);
    } catch (const ExceptionTestBase &base) {
        const ExceptionTestMultiple *whole = dynamic_cast<const ExceptionTestMultiple *>(&base);
        return base.getValue() == 9 && whole != nullptr && whole->getTag() == 77;
    }
    return false;
}

static bool
skipsOtherHandlers() {
    try {
        try {
            throwFailure(3);
        } catch (const ExceptionTestBase &) {
            return false;
        }
    } catch (const ExceptionTestFailure &failure) {
        return failure.getCode() == 3;
    }
    return false;
}

static bool
catchAll() {
    try {
        throw ExceptionTestDerived(1);
    } catch (...) {
        return true;
    }
    return false;
}

static bool
pointerToBase() {
    ExceptionTestDerived object(11);
    try {
        throw &object;
    } catch (ExceptionTestBase *base) {
        return base == &object && base->getValue() == 11;
    }
    return false;
}

static bool
cleanupsRun() {
    int guards = 0;
    int before = ExceptionTestGuard::getUnwinding();
    try {
        recurse(20, &guards);
    } catch (const ExceptionTestFailure &failure) {
        return guards == 21 && failure.getCode() == 5 && ExceptionTestGuard::getUnwinding() - before == 21 &&
               !std::uncaught_exception();
    }
    return false;
}

static bool
rethrow() {
    int inner = 0;
    try {
        try {
            throwFailure(8);
        } catch (const ExceptionTestFailure &) {
            inner++;
            throw;
        }
    } catch (const ExceptionTestFailure &failure) {
        return inner == 1 && failure.getCode() == 8;
    }
    return false;
}

static bool
nestedInHandler() {
    try {
        throwFailure(1);
    } catch (const ExceptionTestFailure &outer) {
        try {
            throwFailure(2);
        } catch (const ExceptionTestFailure &inner) {
            if (inner.getCode() != 2) {
                return false;
            }
        }
        return outer.getCode() == 1;
    }
    return false;
}

static bool
objectDestroyedOnce() {
    int constructed = ExceptionTestCounted::getConstructed();
    int destroyed = ExceptionTestCounted::getDestroyed();
    try {
        throw ExceptionTestCounted();
    } catch (const ExceptionTestCounted &) {
    }
    try {
        try {
            throw ExceptionTestCounted();
        } catch (...) {
            throw;
        }
    } catch (const ExceptionTestCounted &) {
    }
    return ExceptionTestCounted::getConstructed() - constructed == ExceptionTestCounted::getDestroyed() - destroyed &&
           ExceptionTestCounted::getDestroyed() - destroyed >= 2;
}

static bool
standardException() {
    ExceptionTestBase object(1);
    try {
        (void)dynamic_cast<ExceptionTestDerived &>(object);
    } catch (const std::exception &exception) {
        return typeid(exception) == typeid(std::bad_cast);
    }
    return false;
}

static bool
argumentsPopped() {
    return callsWithArguments(10) == 10 + 11 + 12;
}

static bool
noCurrentException() {
    return !std::current_exception() && std::current_exception() == nullptr;
}

static bool
exceptionPointerRethrown() {
    std::exception_ptr pointer;
    const ExceptionTestFailure *first = nullptr;
    try {
        throwFailure(12);
    } catch (const ExceptionTestFailure &failure) {
        first = &failure;
        pointer = std::current_exception();
    }
    if (!pointer || std::current_exception()) {
        return false;
    }
    try {
        std::rethrow_exception(pointer);
    } catch (const ExceptionTestFailure &failure) {
        return &failure == first && failure.getCode() == 12;
    }
    return false;
}

static bool
exceptionPointerToBase() {
    std::exception_ptr pointer = std::make_exception_ptr(ExceptionTestMultiple(4));
    for (int i = 0; i < 2; i++) {
        try {
            std::rethrow_exception(pointer);
        } catch (const ExceptionTestBase &base) {
            if (base.getValue() != 4 || dynamic_cast<const ExceptionTestMultiple *>(&base) == nullptr) {
                return false;
            }
        }
    }
    return true;
}

// The thrown object lives while an exception_ptr refers to it, and is destroyed once, by the last one
static bool
exceptionPointerKeepsObject() {
    int constructed = ExceptionTestCounted::getConstructed();
    int destroyed = ExceptionTestCounted::getDestroyed();
    bool alive = false;
    {
        std::exception_ptr copy;
        {
            std::exception_ptr pointer;
            try {
                throw ExceptionTestCounted();
            } catch (...) {
                pointer = std::current_exception();
            }
            copy = pointer;
            std::exception_ptr moved(static_cast<std::exception_ptr &&>(pointer));
            alive = !pointer && moved == copy;
        }
        int live = (ExceptionTestCounted::getConstructed() - constructed) -
                   (ExceptionTestCounted::getDestroyed() - destroyed);
        alive = alive && live == 1;
        try {
            std::rethrow_exception(copy);
        } catch (const ExceptionTestCounted &) {
            try {
                throw;
            } catch (const ExceptionTestCounted &) {
            }
        }
        live = (ExceptionTestCounted::getConstructed() - constructed) -
               (ExceptionTestCounted::getDestroyed() - destroyed);
        alive = alive && live == 1;
    }
    return alive && ExceptionTestCounted::getConstructed() - constructed ==
                        ExceptionTestCounted::getDestroyed() - destroyed;
}

static bool
rethrownInHandler() {
    std::exception_ptr pointer = std::make_exception_ptr(ExceptionTestFailure(6));
    try {
        throwFailure(1);
    } catch (const ExceptionTestFailure &outer) {
        try {
            std::rethrow_exception(pointer);
        } catch (const ExceptionTestFailure &inner) {
            if (inner.getCode() != 6 || std::current_exception() != pointer) {
                return false;
            }
        }
        return outer.getCode() == 1 && !(std::current_exception() == pointer);
    }
    return false;
}

static void *
captureInThread(void *) {
    std::exception_ptr *pointer = new std::exception_ptr();
    try {
        throwFailure(31);
    } catch (...) {
        *pointer = std::current_exception();
    }
    return pointer;
}

static bool
exceptionPointerAcrossThreads() {
    pthread_t thread;
    if (pthread_create(&thread, nullptr, captureInThread, nullptr) != 0) {
        return false;
    }
    void *result = nullptr;
    pthread_join(thread, &result);
    std::exception_ptr *pointer = (std::exception_ptr *)result;
    bool good = false;
    try {
        std::rethrow_exception(*pointer);
    } catch (const ExceptionTestFailure &failure) {
        good = failure.getCode() == 31;
    }
    delete pointer;
    return good;
}

static void *
threadWork(void *argument) {
    long seed = (long)argument;
    long sum = 0;
    for (int i = 0; i < 2000; i++) {
        int guards = 0;
        try {
            recurse((int)(i % 7), &guards);
        } catch (const ExceptionTestFailure &failure) {
            sum += failure.getCode() + guards;
        }
    }
    return (void *)(sum + seed);
}

static bool
parallelThreads() {
    const int count = 4;
    pthread_t threads[count];
    for (long i = 0; i < count; i++) {
        if (pthread_create(&threads[i], nullptr, threadWork, (void *)i) != 0) {
            return false;
        }
    }
    long expected = 0;
    for (int i = 0; i < 2000; i++) {
        expected += 5 + i % 7 + 1;
    }
    bool good = true;
    for (long i = 0; i < count; i++) {
        void *result = nullptr;
        pthread_join(threads[i], &result);
        good = good && (long)result == expected + i;
    }
    return good;
}

int
main(int argc, char *argv[]) {
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "uncaught") == 0) {
            throw ExceptionTestReported();
        }
        if (strcmp(argv[i], "uncaughtPointer") == 0) {
            std::rethrow_exception(std::make_exception_ptr(ExceptionTestReported()));
        }
    }
    ExceptionTestResults results;
    results.check(exactType(), "exact type");
    results.check(baseClass(), "base class");
    results.check(baseAtOffset(), "base class at an offset");
    results.check(skipsOtherHandlers(), "handlers of other types skipped");
    results.check(catchAll(), "catch (...)");
    results.check(pointerToBase(), "pointer to a base class");
    results.check(cleanupsRun(), "destructors run while unwinding 21 frames");
    results.check(rethrow(), "rethrow");
    results.check(nestedInHandler(), "exception thrown and caught in a handler");
    results.check(objectDestroyedOnce(), "thrown object destroyed once");
    results.check(standardException(), "std::bad_cast from dynamic_cast");
    results.check(argumentsPopped(), "handlers after calls with stack arguments");
    results.check(parallelThreads(), "4 threads throwing at the same time");
    results.check(noCurrentException(), "no current exception outside a handler");
    results.check(exceptionPointerRethrown(), "rethrow_exception after the handler ends, same object");
    results.check(exceptionPointerToBase(), "make_exception_ptr rethrown twice, caught as a base");
    results.check(exceptionPointerKeepsObject(), "exception_ptr keeps the object alive, destroyed once");
    results.check(rethrownInHandler(), "rethrow_exception inside a handler");
    results.check(exceptionPointerAcrossThreads(), "exception_ptr captured in a thread, rethrown in another");
    printf("exceptiontest: %d passed, %d failed\n", results.getPassed(), results.getFailed());
    return results.getFailed() == 0 ? 0 : 1;
}
