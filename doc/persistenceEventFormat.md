# Persistence events: NDJSON format

`MonitoredPersistenceElement` wraps any `PersistenceElement` and reports each of its operations as a `PersistenceEvent`: which data type was read or written, where, with which byte order and value, which bytes were skipped, and which labels were open. Every port has it (Java, TypeScript, C++ and Turbo C++), and every port writes an event in the same text format: one JSON object per line (NDJSON, UTF-8, `\n` after each object).

| Port | Event | Producer of NDJSON lines |
|---|---|---|
| Java | `vsdk.toolkit.io.PersistenceEvent` (record), `toJson()` | `SocketPersistenceEventReporter` (thread that drains a `QueuePersistenceEventSink` into a TCP socket or a stream) |
| TypeScript | `PersistenceEvent` (`@vitral/base`), `toJson()`, `fromJson(line)` | `PostMessagePersistenceEventReporter` posts the same objects from a Web Worker; `PersistenceEventQueue` buffers them |
| C++ | `PersistenceEvent` (class with public fields), `java::String toJson()` | `ConcurrentPersistenceEventQueue` (mutex-protected queue drained by another thread) |
| Turbo C++ | `PersistenceEvent` (class with public fields), `String toJson()` | `RingBufferPersistenceEventSink` (fixed capacity, no threads; values are not captured) |

The C++ and Turbo C++ enumerations prefix their names to stay within the 32 significant characters of Turbo C++ identifiers, and `PersistenceEvent::operationName`, `dataTypeName` and `byteOrderName` give the JSON names: `PERSISTENCE_OP_READ` is `READ`, `PERSISTENCE_FIXED_ASCII_STRING` is `FIXED_ASCII_STRING`, `PERSISTENCE_LITTLE_ENDIAN` is `LITTLE_ENDIAN`. C++ writes `FLOAT32` values with `%.9g` and `FLOAT64` values with `%.17g`, and its `ERROR` events carry the name of the returned status, such as `PERSISTENCE_END_OF_STREAM`.

## Fields

The fields appear in this order. Optional fields are left out when they do not apply.

| Field | JSON type | Presence | Meaning |
|---|---|---|---|
| `sequence` | integer | always | 0, 1, 2... per monitor |
| `operation` | string | always | `READ`, `WRITE`, `SEEK`, `SKIP`, `LABEL_START`, `LABEL_END`, `CLOSE`, `ERROR` |
| `dataType` | string | always | `INT8`, `UINT8`, `INT16`, `UINT16`, `INT32`, `UINT32`, `INT64`, `FLOAT32`, `FLOAT64`, `BOOLEAN`, `BYTES`, `FIXED_ASCII_STRING`, `ASCII_STRING`, `UTF8_STRING`, `ASCII_LINE`, `UTF8_LINE`, `ASCII_TOKEN`, `NONE` (events without data) |
| `byteOrder` | string | always | `LITTLE_ENDIAN`, `BIG_ENDIAN`, `NOT_APPLICABLE` (single bytes, texts, events without data) |
| `offset` | integer | always | First byte touched. For `SEEK`: the position before the seek. For `LABEL_END`: the start of the label |
| `length` | integer | always | Bytes touched. 0 for `SEEK`, `LABEL_START` and `CLOSE`. For `LABEL_END`: the bytes of the whole label. For `ERROR`: the bytes consumed before the failure |
| `targetOffset` | integer | `SEEK` only | The new position |
| `value` | string | when values are captured | The decoded value as text, cut at 64 characters; empty for `BYTES`. Integers in decimal, booleans `true`/`false`. For `LABEL_END`, whether values are captured or not: the text that the reader gave to the label (`PersistenceLabel.setText`), or none |
| `labelId` | integer | always | For `LABEL_START` and `LABEL_END`: the label, numbered 0, 1, 2... per monitor. -1 otherwise |
| `parentLabelId` | integer | always | The innermost label open around the event, or -1 |
| `labelType`, `labelName` | string | `LABEL_START`, `LABEL_END` | The type of the labeled entity (a qualified Java class name such as `vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd`, or a name of the file format such as `Md2Frame`) and its role (`"position"`) |
| `callSite` | object | Java, when captured | `{"className", "method", "file", "line"}`: the innermost stack frame outside the persistence elements. `file` may be `null`, `line` may be -1 |
| `error` | string | `ERROR`; labels closed implicitly | The message of the failure (the exception is still thrown, or the status still returned), or `"implicitly closed"` |

Java and TypeScript write floating point values with the shortest round-trip conversion of their language (C++ with the formats above), so a `FLOAT32` value may differ in its last digits between ports (Java writes `0.1` for the float 0.1f; TypeScript writes the double it reads, `0.10000000149011612`). Consumers that compare values must parse them.

## Rules

- **Position.** The monitor counts positions itself: it starts at the wrapped element's position when that element is seekable, and at 0 otherwise. It asks the wrapped element for its position only after reading or writing a text, whose length depends on the data, and after a failure.
- **Labels.** `startLabel` reports `LABEL_START` and forwards the label to the wrapped element, so monitors can be stacked. `endLabel(l)` reports `LABEL_END` for `l` and for each label started after it and still open, in reverse order; those get `error = "implicitly closed"`. `close()` closes the labels still open in the same way, then reports `CLOSE`. Labels that are not open in the monitor (such as `PersistenceLabel.NONE`) are ignored.
- **Unprocessed ranges.** `SKIP` gives the range jumped over, `[offset, offset + length)`. A `SEEK` whose `targetOffset` is greater than its `offset` also jumps over `[offset, targetOffset)` without reading it. Consumers that build overlays show those ranges as unknown/unprocessed. A `SEEK` backward, or to the same position, skips nothing.
- **Position queries.** `position()` is reported only when position query capture is on (off by default), as a `SEEK` whose `targetOffset` equals its `offset`.
- **Errors.** A failed operation reports `ERROR` with the data type and byte order of the operation, then throws (Java, TypeScript) or returns its status (C++, Turbo C++).
- **Legacy helpers.** Only the instance operations of `PersistenceElement` are monitored. The static helpers of `FilePersistenceElement` that legacy readers call on streams do not go through any element, so they are not reported until the reader is migrated to the interface.

## Examples

```json
{"sequence":0,"operation":"LABEL_START","dataType":"NONE","byteOrder":"NOT_APPLICABLE","offset":0,"length":0,"labelId":0,"parentLabelId":-1,"labelType":"vsdk.toolkit.environment.geometry.surface.Md2Mesh","labelName":"header"}
{"sequence":1,"operation":"READ","dataType":"INT32","byteOrder":"LITTLE_ENDIAN","offset":0,"length":4,"value":"844121161","labelId":-1,"parentLabelId":0,"callSite":{"className":"vsdk.toolkit.io.geometry.Md2Persistence","method":"readHeaderFields","file":"Md2Persistence.java","line":128}}
{"sequence":35,"operation":"LABEL_END","dataType":"NONE","byteOrder":"NOT_APPLICABLE","offset":0,"length":68,"labelId":0,"parentLabelId":-1,"labelType":"vsdk.toolkit.environment.geometry.surface.Md2Mesh","labelName":"header"}
{"sequence":36,"operation":"SEEK","dataType":"NONE","byteOrder":"NOT_APPLICABLE","offset":68,"length":0,"targetOffset":68,"labelId":-1,"parentLabelId":-1}
```

## Labels of `Md2Persistence`

The MD2 readers of the four ports (Java, TypeScript, C++ and Turbo C++) give the same labels:

| Label | Type | Around |
|---|---|---|
| `header` | `vsdk.toolkit.environment.geometry.surface.Md2Mesh` | the 17 header integers |
| `skinNames` / `skinName` | `java.lang.String[]` / `java.lang.String` | each 64-byte name |
| `texCoords` / `texCoord` | `...Vector2Dd[]` / `...Vector2Dd` | each (s, t) |
| `triangles` / `triangle` | `int[][]` | each triangle |
| `vertexIndices`, `texCoordIndices` | `int[]` | the two 3-index rows of a triangle |
| `frames` / `frame` | `Md2Frame[]` / `Md2Frame` | each frame |
| `scale`, `translate` | `...Vector3Dd` | 3 floats each |
| `name` | `java.lang.String` | the 16-byte name of a frame |
| `vertices` / `vertex` | `...Vector3Dd[]` / `...Vector3Dd` | (x, y, z, normal index) |
| `glCommands` / `glCommand` | `Md2GlCommand[]` / `Md2GlCommand` | each command: its count (positive for a strip, negative for a fan) and its vertices. The last `glCommand` holds only the count 0 that ends the list |
