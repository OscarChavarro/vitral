#include "Unwind.h"
#include "kernel/UnwindRegisters.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const uint8_t ehFrameStart[] asm("__eh_frame_start");
extern const uint8_t ehFrameEnd[] asm("__eh_frame_end");

static const int REGISTER_COUNT = UnwindRegisters::COUNT;
static const int STACK_POINTER = UnwindRegisters::STACK_POINTER;
static const int PROGRAM_COUNTER = UnwindRegisters::PROGRAM_COUNTER;

struct _Unwind_Context {
    UnwindRegisters registers;
    uintptr_t argumentsSize;
    uintptr_t canonicalFrameAddress;
    uintptr_t functionStart;
    uintptr_t languageSpecificData;
};

uint16_t
DwarfReader::readUint16() {
    uint16_t value;
    memcpy(&value, position, sizeof(value));
    position += sizeof(value);
    return value;
}

uint32_t
DwarfReader::readUint32() {
    uint32_t value;
    memcpy(&value, position, sizeof(value));
    position += sizeof(value);
    return value;
}

uint64_t
DwarfReader::readUint64() {
    uint64_t value;
    memcpy(&value, position, sizeof(value));
    position += sizeof(value);
    return value;
}

uintptr_t
DwarfReader::readUleb128() {
    uintptr_t value = 0;
    unsigned shift = 0;
    uint8_t byte;
    do {
        byte = *position++;
        if (shift < 8 * sizeof(uintptr_t)) {
            value |= (uintptr_t)(byte & 0x7F) << shift;
        }
        shift += 7;
    } while (byte & 0x80);
    return value;
}

intptr_t
DwarfReader::readSleb128() {
    uintptr_t value = 0;
    unsigned shift = 0;
    uint8_t byte;
    do {
        byte = *position++;
        if (shift < 8 * sizeof(uintptr_t)) {
            value |= (uintptr_t)(byte & 0x7F) << shift;
        }
        shift += 7;
    } while (byte & 0x80);
    if ((byte & 0x40) && shift < 8 * sizeof(uintptr_t)) {
        value |= ~(uintptr_t)0 << shift;
    }
    return (intptr_t)value;
}

size_t
DwarfReader::encodedSize(uint8_t encoding) {
    switch (encoding & 0x0F) {
    case 0x00:
        return sizeof(uintptr_t);
    case 0x02:
    case 0x0A:
        return 2;
    case 0x03:
    case 0x0B:
        return 4;
    case 0x04:
    case 0x0C:
        return 8;
    default:
        return 0;
    }
}

uintptr_t
DwarfReader::readEncoded(uint8_t encoding, uintptr_t functionStart) {
    if (encoding == ENCODING_OMIT) {
        return 0;
    }
    const uint8_t *field = position;
    uintptr_t value;
    switch (encoding & 0x0F) {
    case 0x00:
        value = sizeof(uintptr_t) == 8 ? (uintptr_t)readUint64() : (uintptr_t)readUint32();
        break;
    case 0x01:
        value = readUleb128();
        break;
    case 0x02:
        value = readUint16();
        break;
    case 0x03:
        value = readUint32();
        break;
    case 0x04:
        value = (uintptr_t)readUint64();
        break;
    case 0x09:
        value = (uintptr_t)readSleb128();
        break;
    case 0x0A:
        value = (uintptr_t)(intptr_t)(int16_t)readUint16();
        break;
    case 0x0B:
        value = (uintptr_t)(intptr_t)(int32_t)readUint32();
        break;
    case 0x0C:
        value = (uintptr_t)(intptr_t)(int64_t)readUint64();
        break;
    default:
        fprintf(stderr, "unwind: unknown pointer encoding 0x%x\n", encoding);
        abort();
    }
    if (value == 0) {
        return 0;
    }
    switch (encoding & 0x70) {
    case 0x00:
        break;
    case 0x10:
        value += (uintptr_t)field;
        break;
    case 0x40:
        value += functionStart;
        break;
    default:
        fprintf(stderr, "unwind: unsupported pointer application 0x%x\n", encoding);
        abort();
    }
    if (encoding & 0x80) {
        value = *(const uintptr_t *)value;
    }
    return value;
}

struct UnwindRegisterRule {
    enum Kind { SAME_VALUE, UNDEFINED, SAVED_AT_OFFSET, VALUE_AT_OFFSET, IN_REGISTER };
    Kind kind;
    intptr_t value;
};

struct UnwindFrameRow {
    int cfaRegister;
    intptr_t cfaOffset;
    uintptr_t argumentsSize;
    UnwindRegisterRule rules[REGISTER_COUNT];
};

class UnwindFrameDescription {
public:
    UnwindFrameDescription()
        : functionStart(0), languageSpecificData(0), personality(0), codeAlignment(1), dataAlignment(1),
          returnColumn(PROGRAM_COUNTER), fdeEncoding(0), augmentationData(false), commonInstructions(nullptr),
          commonInstructionsEnd(nullptr), instructions(nullptr), instructionsEnd(nullptr) {}

    bool find(uintptr_t address);
    bool rowAt(uintptr_t address, UnwindFrameRow *row) const;

    uintptr_t getFunctionStart() const { return functionStart; }
    uintptr_t getLanguageSpecificData() const { return languageSpecificData; }
    uintptr_t getPersonality() const { return personality; }
    int getReturnColumn() const { return returnColumn; }

private:
    static const int STATE_DEPTH = 8;
    bool readCommonEntry(const uint8_t *entry, uint8_t *lsdaEncoding);
    bool run(const uint8_t *start, const uint8_t *end, uintptr_t address, UnwindFrameRow *row,
             const UnwindFrameRow *initial) const;

    uintptr_t functionStart;
    uintptr_t languageSpecificData;
    uintptr_t personality;
    uintptr_t codeAlignment;
    intptr_t dataAlignment;
    int returnColumn;
    uint8_t fdeEncoding;
    bool augmentationData;
    const uint8_t *commonInstructions;
    const uint8_t *commonInstructionsEnd;
    const uint8_t *instructions;
    const uint8_t *instructionsEnd;
};

static UnwindRegisterRule
restoredRule(const UnwindFrameRow *initial, int reg) {
    UnwindRegisterRule same = {UnwindRegisterRule::SAME_VALUE, 0};
    return initial != nullptr ? initial->rules[reg] : same;
}

static const uint8_t *
entryContents(const uint8_t *entry, uintptr_t *length) {
    DwarfReader reader(entry);
    uint32_t shortLength = reader.readUint32();
    *length = shortLength == 0xFFFFFFFFU ? (uintptr_t)reader.readUint64() : shortLength;
    return reader.where();
}

bool
UnwindFrameDescription::readCommonEntry(const uint8_t *entry, uint8_t *lsdaEncoding) {
    uintptr_t length;
    const uint8_t *contents = entryContents(entry, &length);
    const uint8_t *end = contents + length;
    DwarfReader reader(contents);
    if (reader.readUint32() != 0) {
        return false;
    }
    uint8_t version = reader.readUint8();
    const char *augmentation = (const char *)reader.where();
    reader.skip(strlen(augmentation) + 1);
    if (augmentation[0] == 'e' && augmentation[1] == 'h') {
        reader.readEncoded(0x00);
    }
    codeAlignment = reader.readUleb128();
    dataAlignment = reader.readSleb128();
    returnColumn = version == 1 ? reader.readUint8() : (int)reader.readUleb128();
    fdeEncoding = 0x00;
    *lsdaEncoding = DwarfReader::ENCODING_OMIT;
    personality = 0;
    augmentationData = augmentation[0] == 'z';
    if (augmentationData) {
        uintptr_t dataLength = reader.readUleb128();
        const uint8_t *dataEnd = reader.where() + dataLength;
        for (const char *letter = augmentation + 1; *letter != '\0'; letter++) {
            if (*letter == 'L') {
                *lsdaEncoding = reader.readUint8();
            } else if (*letter == 'R') {
                fdeEncoding = reader.readUint8();
            } else if (*letter == 'P') {
                uint8_t encoding = reader.readUint8();
                personality = reader.readEncoded(encoding);
            }
        }
        reader.moveTo(dataEnd);
    }
    commonInstructions = reader.where();
    commonInstructionsEnd = end;
    return true;
}

bool
UnwindFrameDescription::find(uintptr_t address) {
    const uint8_t *entry = ehFrameStart;
    while (entry + 4 <= ehFrameEnd) {
        uintptr_t length;
        const uint8_t *contents = entryContents(entry, &length);
        if (length == 0) {
            return false;
        }
        const uint8_t *next = contents + length;
        DwarfReader reader(contents);
        uint32_t commonPointer = reader.readUint32();
        if (commonPointer != 0) {
            const uint8_t *common = contents - commonPointer;
            uint8_t lsdaEncoding;
            if (!readCommonEntry(common, &lsdaEncoding)) {
                return false;
            }
            uintptr_t start = reader.readEncoded(fdeEncoding);
            uintptr_t range = reader.readEncoded(fdeEncoding & 0x0F);
            if (start <= address && address < start + range) {
                functionStart = start;
                languageSpecificData = 0;
                const uint8_t *dataEnd = reader.where();
                if (augmentationData) {
                    uintptr_t dataLength = reader.readUleb128();
                    dataEnd = reader.where() + dataLength;
                    if (lsdaEncoding != DwarfReader::ENCODING_OMIT) {
                        languageSpecificData = reader.readEncoded(lsdaEncoding, start);
                    }
                }
                instructions = dataEnd;
                instructionsEnd = next;
                return true;
            }
        }
        entry = next;
    }
    return false;
}

bool
UnwindFrameDescription::run(const uint8_t *start, const uint8_t *end, uintptr_t address, UnwindFrameRow *row,
                      const UnwindFrameRow *initial) const {
    UnwindFrameRow remembered[STATE_DEPTH];
    int depth = 0;
    uintptr_t location = functionStart;
    DwarfReader reader(start);
    while (reader.where() < end) {
        uint8_t operation = reader.readUint8();
        uint8_t operand = operation & 0x3F;
        int reg = -1;
        UnwindRegisterRule rule = {UnwindRegisterRule::SAME_VALUE, 0};
        bool setsRule = false;
        uintptr_t advance = 0;
        bool advances = false;
        switch (operation & 0xC0) {
        case 0x40:
            advance = operand * codeAlignment;
            advances = true;
            break;
        case 0x80:
            reg = operand;
            rule.kind = UnwindRegisterRule::SAVED_AT_OFFSET;
            rule.value = (intptr_t)reader.readUleb128() * dataAlignment;
            setsRule = true;
            break;
        case 0xC0:
            reg = operand;
            if (reg < REGISTER_COUNT) {
                row->rules[reg] = restoredRule(initial, reg);
            }
            break;
        default:
            switch (operation) {
            case 0x00:
                break;
            case 0x01:
                location = reader.readEncoded(fdeEncoding);
                if (location > address) {
                    return true;
                }
                break;
            case 0x02:
                advance = reader.readUint8() * codeAlignment;
                advances = true;
                break;
            case 0x03:
                advance = reader.readUint16() * codeAlignment;
                advances = true;
                break;
            case 0x04:
                advance = reader.readUint32() * codeAlignment;
                advances = true;
                break;
            case 0x05:
                reg = (int)reader.readUleb128();
                rule.kind = UnwindRegisterRule::SAVED_AT_OFFSET;
                rule.value = (intptr_t)reader.readUleb128() * dataAlignment;
                setsRule = true;
                break;
            case 0x06:
                reg = (int)reader.readUleb128();
                if (reg < REGISTER_COUNT) {
                    row->rules[reg] = restoredRule(initial, reg);
                }
                break;
            case 0x07:
                reg = (int)reader.readUleb128();
                rule.kind = UnwindRegisterRule::UNDEFINED;
                setsRule = true;
                break;
            case 0x08:
                reg = (int)reader.readUleb128();
                rule.kind = UnwindRegisterRule::SAME_VALUE;
                setsRule = true;
                break;
            case 0x09:
                reg = (int)reader.readUleb128();
                rule.kind = UnwindRegisterRule::IN_REGISTER;
                rule.value = (intptr_t)reader.readUleb128();
                setsRule = true;
                break;
            case 0x0A:
                if (depth == STATE_DEPTH) {
                    return false;
                }
                remembered[depth++] = *row;
                break;
            case 0x0B:
                if (depth == 0) {
                    return false;
                }
                *row = remembered[--depth];
                break;
            case 0x0C:
                row->cfaRegister = (int)reader.readUleb128();
                row->cfaOffset = (intptr_t)reader.readUleb128();
                break;
            case 0x0D:
                row->cfaRegister = (int)reader.readUleb128();
                break;
            case 0x0E:
                row->cfaOffset = (intptr_t)reader.readUleb128();
                break;
            case 0x11:
                reg = (int)reader.readUleb128();
                rule.kind = UnwindRegisterRule::SAVED_AT_OFFSET;
                rule.value = reader.readSleb128() * dataAlignment;
                setsRule = true;
                break;
            case 0x12:
                row->cfaRegister = (int)reader.readUleb128();
                row->cfaOffset = reader.readSleb128() * dataAlignment;
                break;
            case 0x13:
                row->cfaOffset = reader.readSleb128() * dataAlignment;
                break;
            case 0x14:
                reg = (int)reader.readUleb128();
                rule.kind = UnwindRegisterRule::VALUE_AT_OFFSET;
                rule.value = (intptr_t)reader.readUleb128() * dataAlignment;
                setsRule = true;
                break;
            case 0x15:
                reg = (int)reader.readUleb128();
                rule.kind = UnwindRegisterRule::VALUE_AT_OFFSET;
                rule.value = reader.readSleb128() * dataAlignment;
                setsRule = true;
                break;
            case 0x2E:
                row->argumentsSize = reader.readUleb128();
                break;
            case 0x2F:
                reg = (int)reader.readUleb128();
                rule.kind = UnwindRegisterRule::SAVED_AT_OFFSET;
                rule.value = -(intptr_t)reader.readUleb128() * dataAlignment;
                setsRule = true;
                break;
            case 0x0F:
            case 0x10:
            case 0x16:
                fprintf(stderr, "unwind: DWARF expressions in call frame information are not supported\n");
                return false;
            default:
                fprintf(stderr, "unwind: unknown call frame instruction 0x%x\n", operation);
                return false;
            }
        }
        if (advances) {
            location += advance;
            if (location > address) {
                return true;
            }
        }
        if (setsRule && reg >= 0 && reg < REGISTER_COUNT) {
            row->rules[reg] = rule;
        }
    }
    return true;
}

bool
UnwindFrameDescription::rowAt(uintptr_t address, UnwindFrameRow *row) const {
    row->cfaRegister = STACK_POINTER;
    row->cfaOffset = 0;
    row->argumentsSize = 0;
    for (int i = 0; i < REGISTER_COUNT; i++) {
        row->rules[i].kind = UnwindRegisterRule::SAME_VALUE;
        row->rules[i].value = 0;
    }
    if (!run(commonInstructions, commonInstructionsEnd, ~(uintptr_t)0, row, nullptr)) {
        return false;
    }
    UnwindFrameRow initial = *row;
    return run(instructions, instructionsEnd, address, row, &initial);
}

class UnwindFrameCursor {
public:
    explicit UnwindFrameCursor(const UnwindRegisters &start) : registers(start), canonicalFrameAddress(0) {}

    bool describe();
    bool stepOut();
    void fillContext(_Unwind_Context *context) const;
    const UnwindFrameDescription &getDescription() const { return description; }
    uintptr_t getCanonicalFrameAddress() const { return canonicalFrameAddress; }

private:
    UnwindRegisters registers;
    UnwindFrameDescription description;
    UnwindFrameRow row;
    uintptr_t canonicalFrameAddress;
};

bool
UnwindFrameCursor::describe() {
    uintptr_t returnAddress = registers.get(PROGRAM_COUNTER);
    if (returnAddress == 0 || !description.find(returnAddress - 1)) {
        return false;
    }
    if (description.getReturnColumn() != PROGRAM_COUNTER || !description.rowAt(returnAddress - 1, &row) ||
        row.cfaRegister >= REGISTER_COUNT) {
        return false;
    }
    canonicalFrameAddress = registers.get(row.cfaRegister) + row.cfaOffset;
    return true;
}

bool
UnwindFrameCursor::stepOut() {
    UnwindRegisters caller = registers;
    for (int i = 0; i < REGISTER_COUNT; i++) {
        const UnwindRegisterRule &rule = row.rules[i];
        switch (rule.kind) {
        case UnwindRegisterRule::SAME_VALUE:
            break;
        case UnwindRegisterRule::UNDEFINED:
            if (i == PROGRAM_COUNTER) {
                return false;
            }
            caller.set(i, 0);
            break;
        case UnwindRegisterRule::SAVED_AT_OFFSET:
            caller.set(i, *(const uintptr_t *)(canonicalFrameAddress + rule.value));
            break;
        case UnwindRegisterRule::VALUE_AT_OFFSET:
            caller.set(i, canonicalFrameAddress + rule.value);
            break;
        case UnwindRegisterRule::IN_REGISTER:
            if (rule.value >= REGISTER_COUNT) {
                return false;
            }
            caller.set(i, registers.get((int)rule.value));
            break;
        }
    }
    caller.set(STACK_POINTER, canonicalFrameAddress);
    registers = caller;
    return registers.get(PROGRAM_COUNTER) != 0;
}

void
UnwindFrameCursor::fillContext(_Unwind_Context *context) const {
    context->registers = registers;
    context->argumentsSize = row.argumentsSize;
    context->canonicalFrameAddress = canonicalFrameAddress;
    context->functionStart = description.getFunctionStart();
    context->languageSpecificData = description.getLanguageSpecificData();
}

static _Unwind_Reason_Code
cleanupPhase(_Unwind_Exception *exception, const UnwindRegisters &start) {
    UnwindFrameCursor cursor(start);
    for (;;) {
        if (!cursor.describe()) {
            return _URC_FATAL_PHASE2_ERROR;
        }
        uintptr_t personality = cursor.getDescription().getPersonality();
        bool handlerFrame = cursor.getCanonicalFrameAddress() == exception->private_2;
        if (personality != 0) {
            _Unwind_Context context;
            cursor.fillContext(&context);
            _Unwind_Action actions = _UA_CLEANUP_PHASE | (handlerFrame ? _UA_HANDLER_FRAME : 0);
            _Unwind_Reason_Code result = ((_Unwind_Personality_Fn)personality)(
                1, actions, exception->exception_class, exception, &context);
            if (result == _URC_INSTALL_CONTEXT) {
                resumeUnwindRegisters(&context.registers);
            }
            if (result != _URC_CONTINUE_UNWIND) {
                return _URC_FATAL_PHASE2_ERROR;
            }
        }
        if (handlerFrame) {
            return _URC_FATAL_PHASE2_ERROR;
        }
        if (!cursor.stepOut()) {
            return _URC_FATAL_PHASE2_ERROR;
        }
    }
}

static _Unwind_Reason_Code
searchPhase(_Unwind_Exception *exception, const UnwindRegisters &start) {
    UnwindFrameCursor cursor(start);
    for (;;) {
        if (!cursor.describe()) {
            return _URC_END_OF_STACK;
        }
        uintptr_t personality = cursor.getDescription().getPersonality();
        if (personality != 0) {
            _Unwind_Context context;
            cursor.fillContext(&context);
            _Unwind_Reason_Code result = ((_Unwind_Personality_Fn)personality)(
                1, _UA_SEARCH_PHASE, exception->exception_class, exception, &context);
            if (result == _URC_HANDLER_FOUND) {
                exception->private_2 = cursor.getCanonicalFrameAddress();
                return _URC_HANDLER_FOUND;
            }
            if (result != _URC_CONTINUE_UNWIND) {
                return _URC_FATAL_PHASE1_ERROR;
            }
        }
        if (!cursor.stepOut()) {
            return _URC_END_OF_STACK;
        }
    }
}

_Unwind_Reason_Code __attribute__((noinline))
unwindRaiseException(_Unwind_Exception *exception) {
    UnwindRegisters start;
    captureUnwindRegisters(&start);
    exception->private_1 = 0;
    exception->private_2 = 0;
    _Unwind_Reason_Code search = searchPhase(exception, start);
    if (search != _URC_HANDLER_FOUND) {
        return search;
    }
    return cleanupPhase(exception, start);
}

void __attribute__((noinline))
unwindResume(_Unwind_Exception *exception) {
    UnwindRegisters start;
    captureUnwindRegisters(&start);
    cleanupPhase(exception, start);
    fputs("terminate called: unwinding failed after a cleanup\n", stderr);
    abort();
}

void
unwindDeleteException(_Unwind_Exception *exception) {
    if (exception->exception_cleanup != nullptr) {
        exception->exception_cleanup(_URC_FOREIGN_EXCEPTION_CAUGHT, exception);
    }
}

uintptr_t
unwindGetGR(_Unwind_Context *context, int index) {
    return index >= 0 && index < REGISTER_COUNT ? context->registers.get(index) : 0;
}

void
unwindSetGR(_Unwind_Context *context, int index, uintptr_t value) {
    if (index >= 0 && index < REGISTER_COUNT) {
        context->registers.set(index, value);
    }
}

uintptr_t
unwindGetIP(_Unwind_Context *context) {
    return context->registers.get(PROGRAM_COUNTER);
}

void
unwindSetIP(_Unwind_Context *context, uintptr_t value) {
    context->registers.set(PROGRAM_COUNTER, value);
    context->registers.set(STACK_POINTER, context->registers.get(STACK_POINTER) + context->argumentsSize);
    context->argumentsSize = 0;
}

uintptr_t
unwindGetLanguageSpecificData(_Unwind_Context *context) {
    return context->languageSpecificData;
}

uintptr_t
unwindGetRegionStart(_Unwind_Context *context) {
    return context->functionStart;
}

uintptr_t
unwindGetCFA(_Unwind_Context *context) {
    return context->canonicalFrameAddress;
}
