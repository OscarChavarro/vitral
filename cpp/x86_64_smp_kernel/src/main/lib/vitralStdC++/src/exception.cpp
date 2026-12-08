#include <exception>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

namespace __cxxabiv1 {
bool
describeCurrentException();
unsigned
uncaughtExceptionCount();
void
addExceptionReference(void *primaryObject);
void
releaseExceptionReference(void *primaryObject);
void *
currentPrimaryException();
[[noreturn]] void
rethrowPrimaryException(void *primaryObject);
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

exception_ptr::exception_ptr(decltype(nullptr)) noexcept : object(nullptr) {}

exception_ptr::exception_ptr(const exception_ptr &other) noexcept : object(other.object) {
    if (object != nullptr) {
        __cxxabiv1::addExceptionReference(object);
    }
}

exception_ptr::exception_ptr(exception_ptr &&other) noexcept : object(other.object) { other.object = nullptr; }

exception_ptr::~exception_ptr() noexcept {
    if (object != nullptr) {
        __cxxabiv1::releaseExceptionReference(object);
    }
}

exception_ptr &
exception_ptr::operator=(const exception_ptr &other) noexcept {
    if (object != other.object) {
        if (other.object != nullptr) {
            __cxxabiv1::addExceptionReference(other.object);
        }
        if (object != nullptr) {
            __cxxabiv1::releaseExceptionReference(object);
        }
        object = other.object;
    }
    return *this;
}

exception_ptr &
exception_ptr::operator=(exception_ptr &&other) noexcept {
    if (this != &other) {
        if (object != nullptr) {
            __cxxabiv1::releaseExceptionReference(object);
        }
        object = other.object;
        other.object = nullptr;
    }
    return *this;
}

exception_ptr::operator bool() const noexcept { return object != nullptr; }

bool
exception_ptr::operator==(const exception_ptr &other) const noexcept { return object == other.object; }

bool
exception_ptr::operator!=(const exception_ptr &other) const noexcept { return object != other.object; }

exception_ptr
exception_ptr::adopt(void *primaryObject) noexcept {
    exception_ptr pointer;
    pointer.object = primaryObject;
    return pointer;
}

void *
exception_ptr::getObject() const noexcept { return object; }

exception_ptr
current_exception() noexcept {
    void *primaryObject = __cxxabiv1::currentPrimaryException();
    if (primaryObject != nullptr) {
        __cxxabiv1::addExceptionReference(primaryObject);
    }
    return exception_ptr::adopt(primaryObject);
}

void
rethrow_exception(exception_ptr pointer) {
    if (!pointer) {
        fputs("terminate called: rethrow_exception of a null exception_ptr\n", stderr);
        terminate();
    }
    __cxxabiv1::rethrowPrimaryException(pointer.getObject());
}

}
