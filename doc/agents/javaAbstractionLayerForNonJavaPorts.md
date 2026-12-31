# Java abstraction layer of the non-Java ports

The Java port uses the JDK. The `cpp`, `turboc` and `typescript` ports reproduce
the part of it that Vitral needs in `<port>/base/src/main/java` (and
`typescript/fs/src/main/java`), so the code above can be written as in Java.
This document describes how close these layers are to JDK 17 and to each other,
and the plan to reduce the differences. The plan is not started.

## What exists

- JDK 17 is the authority: what a port offers under a JDK name behaves as in
  JDK 17. The implementation can be different.
- A class or a method is added when Vitral needs it. Full coverage of the JDK is
  not a goal, and neither are the numbers of missing members.
- Files whose name starts with `_` are internal helpers of the layer.
- Around 180 JDK classes exist in the three ports.

## Limits

### Classes that are not in every port

| Class | Situation |
|---|---|
| `FutureTask`, `ToDoubleFunction` | missing in C++ |
| `CancellationException`, `RejectedExecutionException` | only in TypeScript |
| `HttpRequest`, `HttpResponse` | TypeScript has only an `HttpRequest` interface inside `HttpClient` |
| `Map.Entry` | named `MapEntry` in Turbo C++ |
| `IdentityHashMap`, `StandardCharsets`, `BigDecimal`, `Locale` | used by `java/base`, absent in the three ports, which solve those cases in other ways |

### Members missing

- C++ and Turbo C++: `getCause` and `initCause` of the exceptions, most of
  `ByteBuffer`, and members of `Integer`, `Long`, `Float`, `Boolean`, `Pattern`,
  `Matcher`, `InputStream` and `ReentrantLock`.
- C++: `Math.hypot`, `Math.fma` and `Math.rint`.
- Turbo C++: `String.format`, `Class.getName`, and `Optional.map` and `flatMap`
  (its compilers have no member templates).
- TypeScript: `List` has only `get` and `set`; `String` has no `trim`,
  `endsWith`, `contains`, `replace`, `concat` or `valueOf` (the code uses the
  strings of the language); there is no `Math.asin` or
  `System.currentTimeMillis`.

### Signatures different from Java

| Port | Difference |
|---|---|
| C++, Turbo C++ | `BufferedReader.readLine(String &)` and `ConcurrentLinkedQueue.poll(T *)` return the result in a parameter |
| C++, Turbo C++ | `FileInputStream` and `FileOutputStream` have no constructor from `File` |
| Turbo C++ | `Files` returns a boolean instead of a `Path` or a `String` |
| TypeScript | `HashMap.keySet`, `values` and `entrySet` return arrays; `HashMap` and `HashSet` do not declare `Map` and `Set` |
| All | `IntStream` has only `range`, `parallel`, `sequential`, `isParallel` and `forEach`. C++ and Turbo C++ wait for all the threads before they throw what an action threw (Java does not); Turbo C++ throws a `RuntimeException` with its message, and counts with `long`. In TypeScript a parallel loop runs in the calling thread, because a function can not be sent to a worker |
| All | `HttpClient` and `WebSocket` have an API of their own; `SecureRandom` does not extend `Random` |
| C++ | `ObjectOutputStream` and `ObjectInputStream` have the protocol of Java, but the only objects are `String` and null, because C++ can not list the fields of a class. Another object gives `NotSerializableException` or `ClassNotFoundException` |
| Turbo C++, TypeScript | `ObjectOutputStream` and `ObjectInputStream` use lines of JSON, not the format of Java, and do not extend the streams. In Turbo C++ this part of `java/io` depends on `jackson` |

### Behavior different from Java

The expected values of these cases come from JDK 17.

- C++: in the regular expressions `$` does not match before a final end of line,
  `a{,3}` and `a**` are accepted, `[[:alpha:]]` is a class of POSIX, and the
  escapes that are not supported (`\Z`, `\G`, `\p`, `\Q`, `\x`, `\u`,
  `\h`) throw `PatternSyntaxException`.
- C++: `PriorityQueue.contains` and `remove` compare by order, not with `equals`;
  `Formatter.close` closes the stream also when the write fails;
  `File.mkdirs` is true for an existing folder; `PrintStream.print(null)` writes
  nothing; `String.substring` cuts the range instead of throwing.
- Turbo C++: `Character` knows only ISO-LATIN-1, because a table of all the
  letters does not fit well in its 64 KB of data; `String.valueOf` of a `double`
  has six digits; `Double.parseDouble` takes what `strtod` takes; `File` does not
  normalize its path; and the regular expressions treat escapes as POSIX, with
  `.` matching the end of a line.
- Turbo C++: where `int` has 16 bits, `DataInputStream.readInt` and
  `readUnsignedShort`, and `DataOutputStream.size`, use `long`, and `readUTF`
  takes at most 32766 bytes.

### Classes of the layer that are not from the JDK

| Port | Class | Use |
|---|---|---|
| Turbo C++ | `java/lang/PosixThreads.h` | selects POSIX threads or their replacement with one thread (DOS, Debian 1.1); in about 20 files |
| C++, Turbo C++ | `java/util/concurrent/_CommonPool`, `_ParallelRange` | threads and loops behind the parallel `IntStream`; internal, as the common pool of Java |
| TypeScript | `java/concurrent/*` | workers, shared locks, barriers and counters: 11 files in `base` and `fs`, named in about 40 |
| TypeScript | `java/lang/JavaArray.ts` | named in about 10 files |
| TypeScript | `java/lang/Serial.ts`, `java/lang/Serializable.ts` | duplicates of the ones of `java/io`; `index.ts` exports the one of `java/lang` |

## Future work

In this order. After each step the tests of the three ports pass, both modes of
`cpp/x86_64_smp_kernel` build, and the programs that use Vitral compile.

1. **Take out what is not from the JDK.** Move `PosixThreads` (keep the build
   without threads, the legacy Makefiles and the 8.3 names), `java/concurrent`
   and `JavaArray` to packages of Vitral. Remove the duplicated `Serial` and
   `Serializable`. Decide if `MapEntry` stays as a documented limit.
2. **Complete the members that Vitral uses** and that a port solves in another
   way without a good reason. Candidates: `ByteBuffer`, `String`,
   `Objects.requireNonNull`, `getCause`, and `List`, `Map` and `Set` of
   TypeScript.
3. **Even out the classes between ports**, where the class makes sense in the
   port that lacks it.
4. **Review the different signatures.** It is the last step, because it changes
   the callers, also in the programs that use Vitral (rpkCpp, povCpp and
   others). The differences that a language or an old compiler imposes stay,
   documented in the class.

Check each change of behavior against the installed JDK 17, with generated
inputs and not only with chosen cases.
