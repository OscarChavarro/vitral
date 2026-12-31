# Rust port

Port of Vitral to safe Rust. It has the Java layer: the packages `java`, `javax`,
`jackson` and `org` of the crate `vitral_base`. The plan of the rest is in
[rustPortMigrationPlan.md](../doc/agents/rustPortMigrationPlan.md).

```
scripts/compile.sh      # build, clippy, format and safety checks, tests
scripts/runTests.sh     # only the tests; arguments go to `cargo test`
scripts/clean.sh        # removes `build/`
```

Run the tests with `cargo`: `.cargo/config.toml` sets the variables of the environment that
they need.

It needs `cargo` 1.96 or later and nothing else: there are no external crates.

## Structure

`rust/base` is a mirror of `cpp/base`, and **the first criterion is to resemble the
C++ implementation**: the same packages, classes, methods, attributes, private
classes and algorithms.

- `X.h` and `X.cpp` (or `X.txx`) are one file, `X.rs`, in the same folder.
  `XTest.cpp` is `XTest.rs`, with the same cases.
- `mod.rs` of each package lists its files. A class and its module can not share a
  name, so the module is `X_module`, private, and the class is used as
  `java::lang::String`.
- One crate, as in C++. The layers are checked with the dependency analyzer.

Where C++ and the JDK 17 differ, the port follows C++.

## Rules of the translation

### Safety

- `#![forbid(unsafe_code)]`, without exceptions. No FFI and no external crates.
- A `BORROW` parameter is a reference; `OWN` is the value, or `Box` when it has to be;
  `SHARED` is `Arc` or `Rc`. The type says it, so there are no ownership tags in
  comments. The postfix `Ref` is only for attributes that keep a reference.
- `dispose` and the destructor are `Drop`, only when there is something to do.
- A `null` is `Option`. Mutable static state is a `Mutex`, an atomic or a
  `LazyLock`.

### Names

The names are literal: `getX`, `ArrayList`, `_CFormatter`. What is internal to the
layer but has to be public starts with `_`.

### Text

`java::lang::String` has bytes in UTF-8, and its length and indices count bytes; a
`char` is `u8`. A parameter that is `const String &` or `const char *` in C++ is
`impl AsRef<[u8]>`, so it takes a `String` or a literal. `String::from("...")` makes one,
`_asStr()` gives the text of Rust, and it can be compared with a literal.

### Overloads

Rust has no overloads. In this order:

1. If only the type of an argument changes, one generic method with a small trait:
   `Math::max(a, b)`, `builder.append(value)`, `text.indexOf(token)`. A number is not a
   character: `append(65)` writes "65", and `append(b'A')` or `append('A')` writes "A".
2. If not, the simplest one keeps the name, and the others add the types of the
   parameters that it does not have: `substring(begin)` and `substring_int(begin, end)`,
   `add(element)` and `add_long(position, element)`. The types are the ones of C++. An array with
   its offset and its length is one type: `read()`, `read_bytes(buffer, offset, length)` and
   `read_chars(...)`.
3. A getter with a version for changes: `get` and `get_mut`.

Constructors: `new` has no parameters when that one exists, and the others are
`new_long(capacity)`. A class with only one constructor calls it `new`. An
exception is `IOException::new(message)`, and `IOException::default()` without it.

The operators of Rust are only a shorter form of a method with a name of Java.

### Types

| C++ | Rust |
|---|---|
| `int`, `long`, `long long`, `short` | `i32`, `i64`, `i64`, `i16` |
| `unsigned char`, `char` | `u8` |
| `const T *` that may be null | `Option<&T>` |
| `java::Optional<T>` | `java::util::Optional<T>` |

Java integers wrap: `wrapping_add` and `wrapping_mul` in hashes, generators and
checksums. `>>>` is a shift of the unsigned type.

### Classes

- An interface or an abstract class is a trait. Its methods are also methods of the
  class, so that a caller only needs the class; the `impl` of the trait calls them.
- A nested class `A::B` of C++ that callers use is `A_B`.
- A template argument with `equals` or `hashCode` is `T: Object`; one with an order,
  `T: Comparable`. They are asked for in the methods that use them, not in the
  class.
- A comparator is `impl Comparator<T>`, which a closure also is. The functional
  interfaces that are kept are the classes of `java::util::function`.
- A loop uses `for x in &list`. `iterator()` gives the iterator of Java.
- The key of a map or a set of `String` can also be a literal: `map.get("name")`
  (`_Key`). A map whose values may be null has `Option<V>` and the methods `x_Option`.
- `_inputStreamMethods!`, `_outputStreamMethods!` and `_readerMethods!` write the `impl` of
  a stream class.
- Threads share data with `Arc`, a `Mutex` or an atomic. For tasks that borrow the data of
  their caller, as the ones of a renderer, `Executors::_scopedThreadPool`.
- A parallel loop is `IntStream::range(a, b).parallel().forEach(|i: i32| ...)`, also with
  borrowed data. An action that throws returns a `Result`, and `forEach` gives its `Err`.
- An object that takes another stream has it by value, as `BufferedInputStream<I>`.
  `&mut stream` is also a stream, for one that remains of the caller.

### Errors

- An exception is the `Err` of a `Result` with its class. `?` converts it to its
  superclasses and keeps its class: `isInstanceOf::<EOFException>()` is `instanceof`,
  and `cast::<EOFException>()` is a `catch`.
- `throwable!` declares an exception and the conversions to its superclasses.
- A method that throws classes of different branches returns their nearest common
  superclass, and its comment names them.
- `RuntimeException` and its subclasses are in the signature when a caller catches
  them or a test asserts them. The other errors of a program panic. An `ArrayList` has both
  forms: `list.get(i)` gives an error, and `list[i]` panics.
- `panic!` is never for something that a caller could handle, such as wrong input.

### Comments

A comment describes what the code does, as in C++. A class that is not as in C++ says
it in a paragraph `Rust port note:`.
