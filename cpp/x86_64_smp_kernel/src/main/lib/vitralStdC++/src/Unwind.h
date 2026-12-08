#ifndef __VITRAL_STDCXX_UNWIND__
#define __VITRAL_STDCXX_UNWIND__
#include <stddef.h>
#include <stdint.h>

enum _Unwind_Reason_Code {
    _URC_NO_REASON = 0,
    _URC_FOREIGN_EXCEPTION_CAUGHT = 1,
    _URC_FATAL_PHASE2_ERROR = 2,
    _URC_FATAL_PHASE1_ERROR = 3,
    _URC_NORMAL_STOP = 4,
    _URC_END_OF_STACK = 5,
    _URC_HANDLER_FOUND = 6,
    _URC_INSTALL_CONTEXT = 7,
    _URC_CONTINUE_UNWIND = 8
};

typedef int _Unwind_Action;
static const _Unwind_Action _UA_SEARCH_PHASE = 1;
static const _Unwind_Action _UA_CLEANUP_PHASE = 2;
static const _Unwind_Action _UA_HANDLER_FRAME = 4;
static const _Unwind_Action _UA_FORCE_UNWIND = 8;

struct _Unwind_Exception;
typedef void (*_Unwind_Exception_Cleanup_Fn)(_Unwind_Reason_Code reason, _Unwind_Exception *exception);

struct _Unwind_Exception {
    uint64_t exception_class;
    _Unwind_Exception_Cleanup_Fn exception_cleanup;
    uintptr_t private_1;
    uintptr_t private_2;
} __attribute__((aligned(16)));

struct _Unwind_Context;

typedef _Unwind_Reason_Code (*_Unwind_Personality_Fn)(int version, _Unwind_Action actions, uint64_t exceptionClass,
                                                      _Unwind_Exception *exception, _Unwind_Context *context);

_Unwind_Reason_Code
unwindRaiseException(_Unwind_Exception *exception) asm("_Unwind_RaiseException");
[[noreturn]] void
unwindResume(_Unwind_Exception *exception) asm("_Unwind_Resume");
void
unwindDeleteException(_Unwind_Exception *exception) asm("_Unwind_DeleteException");
uintptr_t
unwindGetGR(_Unwind_Context *context, int index) asm("_Unwind_GetGR");
void
unwindSetGR(_Unwind_Context *context, int index, uintptr_t value) asm("_Unwind_SetGR");
uintptr_t
unwindGetIP(_Unwind_Context *context) asm("_Unwind_GetIP");
void
unwindSetIP(_Unwind_Context *context, uintptr_t value) asm("_Unwind_SetIP");
uintptr_t
unwindGetLanguageSpecificData(_Unwind_Context *context) asm("_Unwind_GetLanguageSpecificData");
uintptr_t
unwindGetRegionStart(_Unwind_Context *context) asm("_Unwind_GetRegionStart");
uintptr_t
unwindGetCFA(_Unwind_Context *context) asm("_Unwind_GetCFA");

class DwarfReader {
public:
    static const uint8_t ENCODING_OMIT = 0xFF;

    explicit DwarfReader(const uint8_t *start) : position(start) {}
    const uint8_t *where() const { return position; }
    void moveTo(const uint8_t *place) { position = place; }
    void skip(uintptr_t count) { position += count; }
    uint8_t readUint8() { return *position++; }
    uint16_t readUint16();
    uint32_t readUint32();
    uint64_t readUint64();
    uintptr_t readUleb128();
    intptr_t readSleb128();
    uintptr_t readEncoded(uint8_t encoding, uintptr_t functionStart = 0);
    static size_t encodedSize(uint8_t encoding);

private:
    const uint8_t *position;
};

#endif
