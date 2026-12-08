#include <exception>
#include <typeinfo>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <pthread.h>
#include "syscalls/Syscalls.h"
#include "kernel/UnwindRegisters.h"
#include "Unwind.h"

namespace __cxxabiv1 {
void *
derivedFrom(const std::type_info &type, const void *object, const std::type_info &target);
const std::type_info *
pointeeOf(const std::type_info &type);
char *
__cxa_demangle(const char *mangled, char *buffer, size_t *length, int *status) asm("__cxa_demangle");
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

static const uint64_t NATIVE_EXCEPTION_CLASS = 0x474E5543432B2B00ULL;
static const uint64_t DEPENDENT_EXCEPTION_CLASS = 0x474E5543432B2B01ULL;

struct CxaThrownException {
    std::type_info *type;
    void (*destructor)(void *);
    CxaThrownException *nextCaught;
    int handlerCount;
    int handlerSwitchValue;
    uintptr_t landingPad;
    void *adjustedPointer;
    CxaThrownException *primary;
    int referenceCount;
    _Unwind_Exception unwindHeader;
} __attribute__((aligned(16)));

static CxaThrownException *
headerOfObject(void *object) {
    return (CxaThrownException *)object - 1;
}

static CxaThrownException *
headerOfUnwind(_Unwind_Exception *unwindException) {
    return (CxaThrownException *)((char *)unwindException - offsetof(CxaThrownException, unwindHeader));
}

static void *
objectOf(CxaThrownException *header) {
    return header + 1;
}

static bool
isCxxException(uint64_t exceptionClass) {
    return exceptionClass == NATIVE_EXCEPTION_CLASS || exceptionClass == DEPENDENT_EXCEPTION_CLASS;
}

static CxaThrownException *
primaryOf(CxaThrownException *header) {
    return header->primary != nullptr ? header->primary : header;
}

static void *
thrownObjectOf(CxaThrownException *header) {
    return objectOf(primaryOf(header));
}

static void
addReference(CxaThrownException *primary) {
    __atomic_add_fetch(&primary->referenceCount, 1, __ATOMIC_RELAXED);
}

static void
releaseReference(CxaThrownException *primary) {
    if (__atomic_sub_fetch(&primary->referenceCount, 1, __ATOMIC_ACQ_REL) == 0) {
        if (primary->destructor != nullptr) {
            primary->destructor(objectOf(primary));
        }
        free(primary);
    }
}

static pthread_once_t keysCreated = PTHREAD_ONCE_INIT;
static pthread_key_t caughtKey;
static pthread_key_t uncaughtKey;

static void
createKeys() {
    pthread_key_create(&caughtKey, nullptr);
    pthread_key_create(&uncaughtKey, nullptr);
}

static CxaThrownException *
caughtExceptions() {
    pthread_once(&keysCreated, createKeys);
    return (CxaThrownException *)pthread_getspecific(caughtKey);
}

static void
setCaughtExceptions(CxaThrownException *header) {
    pthread_once(&keysCreated, createKeys);
    pthread_setspecific(caughtKey, header);
}

static unsigned
uncaughtExceptions() {
    pthread_once(&keysCreated, createKeys);
    return (unsigned)(uintptr_t)pthread_getspecific(uncaughtKey);
}

static void
setUncaughtExceptions(unsigned count) {
    pthread_once(&keysCreated, createKeys);
    pthread_setspecific(uncaughtKey, (const void *)(uintptr_t)count);
}

static void
deleteThrownException(_Unwind_Reason_Code, _Unwind_Exception *unwindException) {
    releaseReference(headerOfUnwind(unwindException));
}

static void
deleteDependentException(_Unwind_Reason_Code, _Unwind_Exception *unwindException) {
    CxaThrownException *dependent = headerOfUnwind(unwindException);
    CxaThrownException *primary = dependent->primary;
    free(dependent);
    releaseReference(primary);
}

void *
allocateException(size_t size) asm("__cxa_allocate_exception");
void
freeException(void *object) asm("__cxa_free_exception");
void
throwException(void *object, std::type_info *type, void (*destructor)(void *)) asm("__cxa_throw");
void *
beginCatch(void *unwindException) asm("__cxa_begin_catch");
void
endCatch() asm("__cxa_end_catch");
void
rethrowException() asm("__cxa_rethrow");
void *
exceptionPointer(void *unwindException) asm("__cxa_get_exception_ptr");
void
callUnexpected(void *unwindException) asm("__cxa_call_unexpected");
_Unwind_Reason_Code
personality(int version, _Unwind_Action actions, uint64_t exceptionClass, _Unwind_Exception *unwindException,
            _Unwind_Context *context) asm("__gxx_personality_v0");
void
pureVirtual() asm("__cxa_pure_virtual");
int
registerAtExit(void (*function)(void *), void *argument, void *handle) asm("__cxa_atexit");
int
guardAcquire(long long *guard) asm("__cxa_guard_acquire");
void
guardRelease(long long *guard) asm("__cxa_guard_release");
void
guardAbort(long long *guard) asm("__cxa_guard_abort");
void
badCast() asm("__cxa_bad_cast");
void
badTypeid() asm("__cxa_bad_typeid");
void *dsoHandle asm("__dso_handle") = nullptr;

void *
allocateException(size_t size) {
    size_t total = (sizeof(CxaThrownException) + size + 15) & ~(size_t)15;
    void *block = aligned_alloc(16, total);
    if (!block) {
        fputs("terminate called: out of memory throwing an exception\n", stderr);
        abort();
    }
    memset(block, 0, sizeof(CxaThrownException));
    return objectOf((CxaThrownException *)block);
}

void
freeException(void *object) { free(headerOfObject(object)); }

void
throwException(void *object, std::type_info *type, void (*destructor)(void *)) {
    CxaThrownException *header = headerOfObject(object);
    header->type = type;
    header->destructor = destructor;
    header->adjustedPointer = object;
    header->referenceCount = 1;
    header->unwindHeader.exception_class = NATIVE_EXCEPTION_CLASS;
    header->unwindHeader.exception_cleanup = deleteThrownException;
    setUncaughtExceptions(uncaughtExceptions() + 1);
    unwindRaiseException(&header->unwindHeader);
    beginCatch(&header->unwindHeader);
    std::terminate();
}

void *
beginCatch(void *unwindException) {
    _Unwind_Exception *exception = (_Unwind_Exception *)unwindException;
    if (!isCxxException(exception->exception_class)) {
        fputs("terminate called: caught an exception that C++ did not throw\n", stderr);
        abort();
    }
    CxaThrownException *header = headerOfUnwind(exception);
    header->handlerCount = header->handlerCount < 0 ? -header->handlerCount + 1 : header->handlerCount + 1;
    CxaThrownException *top = caughtExceptions();
    if (header != top) {
        header->nextCaught = top;
        setCaughtExceptions(header);
    }
    unsigned uncaught = uncaughtExceptions();
    if (uncaught > 0) {
        setUncaughtExceptions(uncaught - 1);
    }
    return header->adjustedPointer;
}

void
endCatch() {
    CxaThrownException *header = caughtExceptions();
    if (header == nullptr) {
        return;
    }
    if (header->handlerCount < 0) {
        if (++header->handlerCount == 0) {
            setCaughtExceptions(header->nextCaught);
        }
    } else if (--header->handlerCount == 0) {
        setCaughtExceptions(header->nextCaught);
        unwindDeleteException(&header->unwindHeader);
    }
}

void
rethrowException() {
    CxaThrownException *header = caughtExceptions();
    if (header == nullptr) {
        fputs("terminate called without an active exception\n", stderr);
        std::terminate();
    }
    header->handlerCount = -header->handlerCount;
    setUncaughtExceptions(uncaughtExceptions() + 1);
    unwindRaiseException(&header->unwindHeader);
    beginCatch(&header->unwindHeader);
    std::terminate();
}

void *
exceptionPointer(void *unwindException) {
    return headerOfUnwind((_Unwind_Exception *)unwindException)->adjustedPointer;
}

void
callUnexpected(void *unwindException) {
    beginCatch(unwindException);
    fputs("terminate called: an exception violated a dynamic exception specification\n", stderr);
    std::terminate();
}

class CxaHandlerSearch {
public:
    enum Result { NOTHING, CLEANUP, HANDLER, TERMINATE };

    CxaHandlerSearch(const std::type_info *thrownType, void *thrownObject)
        : thrownType(thrownType), thrownObject(thrownObject), switchValue(0), landingPad(0),
          adjustedPointer(thrownObject) {}

    Result scan(_Unwind_Context *context);
    int getSwitchValue() const { return switchValue; }
    uintptr_t getLandingPad() const { return landingPad; }
    void *getAdjustedPointer() const { return adjustedPointer; }

private:
    static const std::type_info *typeAt(const uint8_t *typeTable, uint8_t typeEncoding, uintptr_t index);
    bool catches(const std::type_info *catchType, void **adjusted) const;
    bool specificationAllows(const uint8_t *typeTable, uint8_t typeEncoding, const uint8_t *list) const;

    const std::type_info *thrownType;
    void *thrownObject;
    int switchValue;
    uintptr_t landingPad;
    void *adjustedPointer;
};

const std::type_info *
CxaHandlerSearch::typeAt(const uint8_t *typeTable, uint8_t typeEncoding, uintptr_t index) {
    DwarfReader reader(typeTable - index * DwarfReader::encodedSize(typeEncoding));
    return (const std::type_info *)reader.readEncoded(typeEncoding);
}

bool
CxaHandlerSearch::catches(const std::type_info *catchType, void **adjusted) const {
    if (catchType == nullptr) {
        *adjusted = thrownObject;
        return true;
    }
    if (thrownType == nullptr) {
        return false;
    }
    const std::type_info *catchPointee = __cxxabiv1::pointeeOf(*catchType);
    const std::type_info *thrownPointee = __cxxabiv1::pointeeOf(*thrownType);
    if (catchPointee != nullptr && thrownPointee != nullptr) {
        void *pointer = *(void **)thrownObject;
        if (*catchPointee == *thrownPointee || strcmp(catchPointee->name(), "v") == 0) {
            *adjusted = pointer;
            return true;
        }
        void *base = pointer ? __cxxabiv1::derivedFrom(*thrownPointee, pointer, *catchPointee) : nullptr;
        if (base != nullptr) {
            *adjusted = base;
            return true;
        }
        return false;
    }
    if (*catchType == *thrownType) {
        *adjusted = thrownObject;
        return true;
    }
    void *base = __cxxabiv1::derivedFrom(*thrownType, thrownObject, *catchType);
    if (base != nullptr) {
        *adjusted = base;
        return true;
    }
    return false;
}

bool
CxaHandlerSearch::specificationAllows(const uint8_t *typeTable, uint8_t typeEncoding, const uint8_t *list) const {
    DwarfReader reader(list);
    for (;;) {
        uintptr_t index = reader.readUleb128();
        if (index == 0) {
            return false;
        }
        void *adjusted;
        if (catches(typeAt(typeTable, typeEncoding, index), &adjusted)) {
            return true;
        }
    }
}

CxaHandlerSearch::Result
CxaHandlerSearch::scan(_Unwind_Context *context) {
    const uint8_t *data = (const uint8_t *)unwindGetLanguageSpecificData(context);
    if (data == nullptr) {
        return NOTHING;
    }
    uintptr_t ip = unwindGetIP(context) - 1;
    uintptr_t functionStart = unwindGetRegionStart(context);
    DwarfReader reader(data);
    uint8_t landingPadStartEncoding = reader.readUint8();
    uintptr_t landingPadStart = landingPadStartEncoding == DwarfReader::ENCODING_OMIT
                                    ? functionStart
                                    : reader.readEncoded(landingPadStartEncoding, functionStart);
    uint8_t typeEncoding = reader.readUint8();
    const uint8_t *typeTable = nullptr;
    if (typeEncoding != DwarfReader::ENCODING_OMIT) {
        uintptr_t offset = reader.readUleb128();
        typeTable = reader.where() + offset;
    }
    uint8_t callSiteEncoding = reader.readUint8();
    uintptr_t callSiteLength = reader.readUleb128();
    const uint8_t *callSitesEnd = reader.where() + callSiteLength;
    const uint8_t *actionTable = callSitesEnd;
    while (reader.where() < callSitesEnd) {
        uintptr_t start = reader.readEncoded(callSiteEncoding);
        uintptr_t length = reader.readEncoded(callSiteEncoding);
        uintptr_t pad = reader.readEncoded(callSiteEncoding);
        uintptr_t action = reader.readUleb128();
        if (ip < functionStart + start) {
            return TERMINATE;
        }
        if (ip >= functionStart + start + length) {
            continue;
        }
        if (pad == 0) {
            return NOTHING;
        }
        landingPad = landingPadStart + pad;
        if (action == 0) {
            return CLEANUP;
        }
        bool cleanup = false;
        const uint8_t *record = actionTable + action - 1;
        for (;;) {
            DwarfReader actionReader(record);
            intptr_t filter = actionReader.readSleb128();
            const uint8_t *displacementField = actionReader.where();
            intptr_t displacement = actionReader.readSleb128();
            if (filter > 0) {
                void *adjusted;
                if (catches(typeAt(typeTable, typeEncoding, (uintptr_t)filter), &adjusted)) {
                    switchValue = (int)filter;
                    adjustedPointer = adjusted;
                    return HANDLER;
                }
            } else if (filter == 0) {
                cleanup = true;
            } else if (!specificationAllows(typeTable, typeEncoding, typeTable + (-filter) - 1)) {
                switchValue = (int)filter;
                adjustedPointer = thrownObject;
                return HANDLER;
            }
            if (displacement == 0) {
                break;
            }
            record = displacementField + displacement;
        }
        return cleanup ? CLEANUP : NOTHING;
    }
    return TERMINATE;
}

static _Unwind_Reason_Code
installLandingPad(_Unwind_Context *context, _Unwind_Exception *unwindException, int switchValue,
                  uintptr_t landingPad) {
    unwindSetGR(context, UnwindRegisters::EXCEPTION_OBJECT, (uintptr_t)unwindException);
    unwindSetGR(context, UnwindRegisters::HANDLER_SWITCH, (uintptr_t)(intptr_t)switchValue);
    unwindSetIP(context, landingPad);
    return _URC_INSTALL_CONTEXT;
}

[[noreturn]] static void
terminateFromPersonality(_Unwind_Exception *unwindException) {
    beginCatch(unwindException);
    fputs("terminate called: an exception left a function that may not throw\n", stderr);
    std::terminate();
}

_Unwind_Reason_Code
personality(int version, _Unwind_Action actions, uint64_t exceptionClass, _Unwind_Exception *unwindException,
            _Unwind_Context *context) {
    if (version != 1 || unwindException == nullptr || context == nullptr) {
        return _URC_FATAL_PHASE1_ERROR;
    }
    bool native = isCxxException(exceptionClass);
    CxaThrownException *header = native ? headerOfUnwind(unwindException) : nullptr;
    if (native && actions == (_UA_CLEANUP_PHASE | _UA_HANDLER_FRAME)) {
        return installLandingPad(context, unwindException, header->handlerSwitchValue, header->landingPad);
    }
    CxaHandlerSearch search(native ? header->type : nullptr, native ? thrownObjectOf(header) : nullptr);
    CxaHandlerSearch::Result result = search.scan(context);
    if (result == CxaHandlerSearch::TERMINATE) {
        if (native) {
            terminateFromPersonality(unwindException);
        }
        return _URC_FATAL_PHASE1_ERROR;
    }
    if (actions & _UA_SEARCH_PHASE) {
        if (result != CxaHandlerSearch::HANDLER) {
            return _URC_CONTINUE_UNWIND;
        }
        if (native) {
            header->handlerSwitchValue = search.getSwitchValue();
            header->landingPad = search.getLandingPad();
            header->adjustedPointer = search.getAdjustedPointer();
        }
        return _URC_HANDLER_FOUND;
    }
    if (actions & _UA_HANDLER_FRAME) {
        if (result != CxaHandlerSearch::HANDLER) {
            return _URC_FATAL_PHASE2_ERROR;
        }
        return installLandingPad(context, unwindException, search.getSwitchValue(), search.getLandingPad());
    }
    if (result == CxaHandlerSearch::CLEANUP) {
        return installLandingPad(context, unwindException, 0, search.getLandingPad());
    }
    return _URC_CONTINUE_UNWIND;
}

namespace __cxxabiv1 {
bool
describeCurrentException() {
    CxaThrownException *header = caughtExceptions();
    if (header == nullptr) {
        return false;
    }
    const char *name = header->type->name();
    int status = -1;
    char *readable = __cxa_demangle(name, nullptr, nullptr, &status);
    fprintf(stderr, "terminate called after throwing an instance of '%s'\n", status == 0 && readable ? readable : name);
    free(readable);
    const std::exception *base =
        (const std::exception *)derivedFrom(*header->type, thrownObjectOf(header), typeid(std::exception));
    if (base) {
        fprintf(stderr, "  what():  %s\n", base->what());
    }
    return true;
}

unsigned
uncaughtExceptionCount() {
    return uncaughtExceptions();
}

void
addExceptionReference(void *primaryObject) {
    addReference(headerOfObject(primaryObject));
}

void
releaseExceptionReference(void *primaryObject) {
    releaseReference(headerOfObject(primaryObject));
}

void *
currentPrimaryException() {
    CxaThrownException *header = caughtExceptions();
    return header != nullptr ? thrownObjectOf(header) : nullptr;
}

void
rethrowPrimaryException(void *primaryObject) {
    CxaThrownException *primary = headerOfObject(primaryObject);
    CxaThrownException *dependent = (CxaThrownException *)aligned_alloc(16, sizeof(CxaThrownException));
    if (!dependent) {
        fputs("terminate called: out of memory rethrowing an exception\n", stderr);
        abort();
    }
    memset(dependent, 0, sizeof(CxaThrownException));
    addReference(primary);
    dependent->type = primary->type;
    dependent->adjustedPointer = primaryObject;
    dependent->primary = primary;
    dependent->unwindHeader.exception_class = DEPENDENT_EXCEPTION_CLASS;
    dependent->unwindHeader.exception_cleanup = deleteDependentException;
    setUncaughtExceptions(uncaughtExceptions() + 1);
    unwindRaiseException(&dependent->unwindHeader);
    beginCatch(&dependent->unwindHeader);
    std::terminate();
}
}

void
pureVirtual() {
    fputs("pure virtual method called\n", stderr);
    abort();
}

int
registerAtExit(void (*)(void *), void *, void *) { return 0; }

int
guardAcquire(long long *guard) {
    char *state = (char *)guard;
    int *word = (int *)(state + 4);
    for (;;) {
        if (__atomic_load_n(state, __ATOMIC_ACQUIRE)) {
            return 0;
        }
        int expected = 0;
        if (__atomic_compare_exchange_n(word, &expected, 1, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
            return 1;
        }
        Syscalls::futexWait(word, 1, 0);
    }
}

void
guardRelease(long long *guard) {
    char *state = (char *)guard;
    int *word = (int *)(state + 4);
    __atomic_store_n(state, 1, __ATOMIC_RELEASE);
    __atomic_store_n(word, 0, __ATOMIC_SEQ_CST);
    Syscalls::futexWake(word, INT_MAX);
}

void
guardAbort(long long *guard) {
    int *word = (int *)((char *)guard + 4);
    __atomic_store_n(word, 0, __ATOMIC_SEQ_CST);
    Syscalls::futexWake(word, INT_MAX);
}

void
badCast() { throw std::bad_cast(); }
void
badTypeid() { throw std::bad_typeid(); }
