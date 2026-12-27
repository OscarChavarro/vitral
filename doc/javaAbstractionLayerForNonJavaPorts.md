# Java abstraction layer of the non-Java ports

Status: findings of a review made on 2026-12-26 (commit `7e95bea4d`), and a
suggested plan. **The plan is pending: nothing of it has been started.**

## Purpose

The Java port uses the JDK directly. The `cpp`, `turboc` and `typescript`
ports reproduce the part of the JDK that Vitral needs in their `java` layer
(`<port>/base/src/main/java`, and also `typescript/fs/src/main/java`), so that
the code above it can be written as in Java.

This document describes how close these layers are to each other and to
JDK 17, and what is suggested to do about the differences.

## Goals and non-goals

- Full coverage of JDK 17 is **not** a goal. A class or method is added when
  Vitral needs it.
- An implementation identical to the one of the JDK is **not** a goal either.
  Each port may use the means of its language and platform.
- What a port does offer under a JDK name should behave as in JDK 17, which
  is the authority when a port and Java differ.
- The layer should contain only what exists in the JDK, plus the internal
  helpers that it needs. Classes that are not from the JDK belong elsewhere.

The numbers below measure distance, they are not a list of work to complete.

## How it was measured

The public and protected API of each port was extracted from its sources (with
clang for C++ and TurboC, with the TypeScript compiler for TypeScript) and
compared by overload with the API of the installed JDK 17.0.8, read by
reflection. The use of the JDK by `java/base/src/main` was obtained with the
Java compiler.

- Only the API was reviewed: no behaviour was tested in this review.
- Types do not map exactly between languages (`long` for `int` sizes, an array
  followed by its length, native strings), so counts are approximate.
- `ArrayList` is left out: it has a pending topic of its own.

## Findings: parity between the ports

### Classes

Of the 187 JDK classes present in at least one port, 179 are in all three.

| Class | Situation |
|---|---|
| `FutureTask`, `ToDoubleFunction` | Missing in C++ |
| `CancellationException`, `RejectedExecutionException` | Only in TypeScript |
| `HttpRequest`, `HttpResponse` | Missing in TypeScript, which only has an `HttpRequest` interface inside the `HttpClient` module |
| `Map.Entry` | Named `MapEntry` in TurboC |
| `WebSocket.Listener` | In all three, but nested in `WebSocket` in C++ and TurboC and a separate file in TypeScript |

### Members

Members that a port lacks and at least one other port has:

| Port | Classes with gaps | Missing methods, constructors and constants |
|---|---|---|
| C++ | 110 | 429 |
| TurboC | 111 | 445 |
| TypeScript | 34 | 85 |

- **C++ and TurboC** share nearly all their gaps: `getCause` and `initCause`
  in 44 exception classes, most of `ByteBuffer`, and many members of
  `Integer`, `Long`, `Float`, `Boolean`, `Pattern`, `Matcher`, `InputStream`
  and `ReentrantLock`.
- **Only C++** lacks `Math.hypot`, `Math.fma` and `Math.rint`.
- **Only TurboC** lacks `String.format`, `Class.getName`, `Optional.map` and
  several methods of `AtomicLong`. Some come from its compilers, which have no
  member templates.
- **TypeScript** has incomplete `List`, `Map` and `Set` interfaces (`List` has
  no `add`, `remove` or `clear`), a `String` without `trim`, `endsWith`,
  `contains`, `replace`, `concat` or `valueOf`, and no `Math.asin` or
  `System.currentTimeMillis`.

## Findings: compatibility with JDK 17

`java/base` uses 585 JDK members of classes that exist in some port. Those
without a direct equivalent are 204 in C++, 211 in TurboC and 149 in
TypeScript. Part of them are covered by the language itself, such as
`System.arraycopy` or `Integer.intValue`.

### Signatures that differ from Java

| Port | Difference |
|---|---|
| C++, TurboC | `BufferedReader.readLine(String &)` and `ConcurrentLinkedQueue.poll(T *)` return the result through a parameter |
| C++, TurboC | `FileInputStream` and `FileOutputStream` have no constructor from `File` |
| TurboC | `Files` returns a boolean instead of a `Path` or `String` |
| TurboC | `append` returns nothing, so calls can not be chained |
| TypeScript | `HashMap.keySet`, `values` and `entrySet` return arrays |
| TypeScript | `HashMap` does not declare that it implements `Map`, nor `HashSet` that it implements `Set` |
| All | `HttpClient` and `WebSocket` have an API of their own |
| All | `SecureRandom` does not extend `Random` |
| C++ | `ObjectOutputStream` and `ObjectInputStream` have the hierarchy, the methods, the exceptions and the binary protocol of Java, but the only objects are `String` and null: C++ can not list the fields of a class. `writeObject` of another object throws `NotSerializableException`, and `readObject` of one throws `ClassNotFoundException`. `readObject` returns a new `String` that the caller deletes. A caller that has another value converts it to a text (JSON, with `jackson`) or writes its primitive values |
| TurboC, TypeScript | `ObjectOutputStream` and `ObjectInputStream` write and read lines of JSON instead of the binary format of Java. They do not extend `OutputStream` and `InputStream` nor have `writeInt`, `writeUTF` and the like. In TurboC they take a Jackson `JsonNode`, so this part of `java/io` depends on `jackson`. `DataOutputStream` and `DataInputStream` do not have all the methods of `DataOutput` and `DataInput`, that the C++ ones have |

### JDK classes used by Java and absent in every port

There are 46. The most used in `java/base` are `IdentityHashMap` (146 uses),
`StandardCharsets` (33), `BigDecimal` (22) and `Locale` (16). The ports solve
these cases in other ways, so their absence is not by itself a defect.

## Findings: classes that are not from the JDK

| Port | Class | Notes |
|---|---|---|
| TurboC | `java/lang/PosixThreads.h` | Selects the POSIX threads or their single threaded replacement for systems without them (Debian 1.1, DOS). Named in 20 files. It must be moved, not just deleted |
| TurboC | `java/util/MapEntry.h` | It is `Map.Entry` under another name |
| TypeScript | `java/concurrent/*` | 11 files in `base` and `fs` (workers, shared locks, barriers and counters). There is no such package in Java. Named in about 40 files |
| TypeScript | `java/lang/JavaArray.ts` | Named in 11 files |
| TypeScript | `java/lang/Serial.ts`, `java/lang/Serializable.ts` | Duplicates: the JDK has them in `java.io`, where the port also has them. `index.ts` exports the `Serializable` of `java/lang` |

These are not in that situation:

- Files whose name starts with `_` are internal helpers of the layer.
- `TimSort` exists in the JDK (`java.util.TimSort`), although it is not public.

## Suggested plan (pending)

1. **Remove from the layer the classes that are not from the JDK.** This goes
   first.
   - Move `PosixThreads` of TurboC to a package of Vitral, keeping the build
     without threads, the legacy Makefiles and the 8.3 name mapping working.
   - Move `java/concurrent` and `JavaArray` of TypeScript to a package of
     Vitral.
   - Remove the duplicated `Serial` and `Serializable` of TypeScript.
   - Decide whether `MapEntry` of TurboC stays, as a documented limit of its
     compilers, or becomes nested in `Map`.
2. **Complete the members that Vitral uses.** Only those that `java/base`
   needs and that the ports now solve in a different way without a good
   reason. Candidates: `ByteBuffer`, `String`, `Objects.requireNonNull`,
   `getCause`, and the `List`, `Map` and `Set` interfaces of TypeScript.
3. **Even out the classes between ports**, where the class makes sense in the
   port that lacks it.
4. **Review the signatures that differ.** This goes last because it changes
   the code that calls them, also in the programs that use Vitral (such as
   `rpkCpp` and `povCpp`). Differences imposed by a language or a legacy
   compiler stay, documented in the class.

`ArrayList` is reviewed separately.

Each step should keep the tests of the three ports passing, both modes of
`cpp/x86_64_smp_kernel` building, and the programs that use Vitral compiling.
