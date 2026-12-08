#include <exception>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

namespace __cxxabiv1 {
bool
describeCurrentException();
unsigned
uncaughtExceptionCount();
}

namespace std {
exception::exception() noexcept {}
exception::exception(const exception &) noexcept {}
exception &
exception::operator=(const exception &) noexcept { return *this; }
exception::~exception() noexcept {}
const char *
exception::what() const noexcept { return "std::exception"; }

bad_exception::bad_exception() noexcept {}
bad_exception::~bad_exception() noexcept {}
const char *
bad_exception::what() const noexcept { return "std::bad_exception"; }

static void
defaultTerminate() {
    if (!__cxxabiv1::describeCurrentException()) {
        fputs("terminate called\n", stderr);
    }
    abort();
}

static terminate_handler currentTerminate = defaultTerminate;

terminate_handler
set_terminate(terminate_handler handler) noexcept {
    terminate_handler old = currentTerminate;
    currentTerminate = handler ? handler : defaultTerminate;
    return old;
}

terminate_handler
get_terminate() noexcept { return currentTerminate; }

void
terminate() noexcept {
    currentTerminate();
    abort();
}

bool
uncaught_exception() noexcept { return __cxxabiv1::uncaughtExceptionCount() > 0; }

exception_ptr::exception_ptr() noexcept : object(nullptr) {}
exception_ptr::operator bool() const noexcept { return object != nullptr; }

exception_ptr
current_exception() noexcept { return exception_ptr(); }

void
rethrow_exception(exception_ptr) {
    fputs("terminate called: rethrow_exception\n", stderr);
    abort();
}

}
