# Command line options

Every VITRAL program, and every program built on VITRAL (RenderPark), declares
its command line with the package `vsdk/toolkit/common/commandLineOptions`
(C++: `cpp/base/src/main`) and follows the style of this document. No program
walks `argv` by hand.

The package parses, checks values and ranges, reports errors, and writes the
help, a Markdown reference and the resolved configuration from the same
declarations. Its golden texts are in `etc/commandLineOptions`
(`sampleHelp.txt`, `sampleReference.md`, `sampleConfiguration.txt`); the
ports produce the same texts byte for byte.

## 1. Style

- **Long options** are `--` followed by lower-case ASCII words joined by `-`,
  for example `--camera-position`. They never use camel case, upper case or
  underscores.
- **Short options** are a single letter after `-`. They exist only for the
  standard options (§2). There is no clustering (`-ab`) and no attached value
  (`-o2`).
- **Values** come as separate arguments (`--width 640`) or after `=`
  (`--width=640`).
  - An option with several values takes exactly that many:
    `--camera-position 8.16 1.99 0.81`.
  - After `=`, the values are separated by commas:
    `--camera-position=8.16,1.99,0.81`.
  - Values are taken by count, so a negative number is a value, not an
    option.
- **Lists of files** repeat the option, once per file and in their order:
  `--overlay a.png --overlay b.png`. There are no lists of files inside one
  value, since a file name may hold any separator.
- **Booleans** are flags: `--name` sets the value to true. `--no-name` sets it
  to false; it exists where the default is true, or where a script may need
  to say so. There are no `yes`/`no` values.
- **Choice values** are lower-case words joined by `-`, for example
  `gauss-seidel`. They must match exactly, and the help lists them.
- **No abbreviations** of option names or of choice values.
- **Operands** (positional arguments) are only for input files. Their names
  appear in the usage line, as in `[options] SCENE.mgf`. Outputs and settings
  are options. `--` ends the options.
- **Module options** start with the value that selects the module. For
  example, `--radiance-method galerkin` selects the module whose options are
  `--galerkin-*`. Options that every module shares have no prefix
  (`--threads`).
- **Units** are part of the name when the unit of a value is not obvious, as
  in `--marker-size-mm`.
- **Environment variables** only give default values. Each one has an option
  with the same meaning, for example `SCENE_EDITOR_GUI_LANGUAGE` and
  `--gui-language`.
- **Window system options keep the X Toolkit spelling** (§5): `-display`,
  `-geometry`, `-title`, `-iconic` and `-fn`. They are the only long names
  with a single dash, and they mean the same in every program, whatever
  library opens its windows.
- **Window size** comes from `-geometry`. `--width` and `--height` give the
  size of an image written to a file.
- **`-Dkey=value`** sets a Java style system property, and only in the
  programs that enable it (`enableSystemProperties`). A setting is never
  offered both as an option and as a property.

## 2. Standard names

One concept has one spelling in every program:

| Option | Meaning |
|---|---|
| `--help`, `-h` | Print the help and exit 0 (every program, given by the parser) |
| `--print-configuration` | Print the resolved value of every option, as a command line that reproduces it, and exit 0 (`enablePrintConfiguration`) |
| `--output FILE`, `-o` | Main output file |
| `--output-dir DIR` | Output folder |
| `--width N`, `--height N` | Size of the output image, in pixels |
| `--threads N` | Worker threads (`0`: one per processor) |
| `--parallel` | Use the parallel executor, in programs whose parallelism is on or off |
| `--offline` | Render without a window |
| `--scene FILE` | Scene to load, when it is not the operand |
| `--tangible-server URL` | Tangible interface server |
| `--gui-language NAME` | GUI definition of `etc/gui` |
| `--automation-service` | Start the MCP automation service |
| `--verbose` | More messages on standard error |
| `--video-mode NAME` | Graphics mode of the minimal kernel's programs |
| `-display NAME` | X display |
| `-geometry WxH+X+Y` | Window size and place, in X11 geometry syntax |
| `-title TEXT` | Window title |
| `-iconic` | Start minimized |
| `-fn FONT` | Window system font, in programs that draw text with window system fonts |

## 3. API

### Classes

| Class | Role |
|---|---|
| `CommandLineOption` | Abstract option. It holds the long name, an optional short letter, the value names shown in the help, the description, `isGiven()`, `setRequired()` and `isPresent()` (the option was on the command line, even with a value that failed) |
| `FlagOption(name, description, default, negatable)` | A boolean. A negatable flag also answers to `--no-<name>` |
| `IntegerOption`, `LongOption`, `DoubleOption` | Numbers, with `setRange(min, max)` or `setMinimum(min)` (bounds included) |
| `StringOption`, `FileOption` | Text. `FileOption` only changes the value name in the help to `FILE` |
| `FileListOption(name, description)` | Files given by repeating the option: each time adds one (`getValueListSize`, `getValueAt`). The default is the empty list, the help says that it can be given several times, and `--print-configuration` writes it once per file |
| `ChoiceOption(name, valueName, description, choices, count, default)` | One value from a table of `CommandLineChoice {name, value, description}`. The value is an `int` that the group turns into its enum |
| `ChoiceListOption` | A comma-separated list of choices |
| `Vector2DdOption`, `Vector3DdOption`, `ColorRgbOption` | Two or three numbers, with an optional range for every component. `ColorRgbOption` can be declared without a default value (`hasValue()`) |
| `CommandLineOptionGroup(name, title)` | A named, titled list of options. The options are members of the subclass and are not owned by the group. `setRequirement(selector, value)` makes the group apply only when a choice option has that value |
| `CommandLineParser(program, operandsUsage)` | Registry of the groups. Methods: `setDescription`, `setOperandCount(min, max)`, `setUnknownOptionPolicy`, `setRepetitionPolicy`, `enableCaseInsensitiveNames`, `enablePrintConfiguration`, `enableSystemProperties`, `addRenamedOption(old, new)` (C++ only for now), `addGroup`, `parse(argc, argv)` or `parse(java::ArrayList<java::String>)`, and `reportOutcome` |
| `CommandLineParseResult` | Status (`OK`, `HELP_REQUESTED`, `CONFIGURATION_REQUESTED`, `ERROR_FOUND`), diagnostics, operands, kept arguments and `writeRemainingArguments(&argc, argv)` |
| `CommandLineDiagnostics` | Errors and warnings |
| `CommandLineHelpFormatter` | Help text wrapped at 79 columns (`appendHelp`), the Markdown reference, and the `--print-configuration` text |
| `WindowSystemOptions` (`vsdk/toolkit/gui`) | The group of the window system options (§5) |

The package builds in the minimal kernel. It uses no STL and no exceptions:
values are converted with `strtol`/`strtod`, and with full-text checks.

### A complete program

A group declares its options as private members, gives getters, and may write
a configuration object with `applyTo(...)`. Its choice tables and defaults are
private static class members.

```cpp
// Rasterizer2DOptions.h
class Rasterizer2DOptions : public CommandLineOptionGroup {
  public:
    enum Mode { LINE = 0, POLYGON = 1, SMOOTH = 2 };

  private:
    static const char *const DEFAULT_OUTPUT_FILE;
    static const int DEFAULT_OUTPUT_WIDTH = 640;
    static const CommandLineChoice MODES[];
    static const int MODE_COUNT = 3;

    ChoiceOption mode;
    FileOption output;
    IntegerOption width;

  public:
    Rasterizer2DOptions();
    Mode getMode() const;
    const java::String &getOutputFile() const;
    int getWidth() const;
};

// Rasterizer2DOptions.cpp
const char *const Rasterizer2DOptions::DEFAULT_OUTPUT_FILE = "output1.png";

const CommandLineChoice Rasterizer2DOptions::MODES[] = {
    {"line", Rasterizer2DOptions::LINE, "A star of red lines"},
    {"polygon", Rasterizer2DOptions::POLYGON, "A filled polygon with a hole"},
    {"smooth", Rasterizer2DOptions::SMOOTH, "Interpolated vertex colors"}
};

Rasterizer2DOptions::Rasterizer2DOptions():
    CommandLineOptionGroup("rasterizer2D", "Rasterizer options"),
    mode("mode", "MODE", "Drawing to make.", MODES, MODE_COUNT, LINE),
    output("output", "PNG image file to write.", DEFAULT_OUTPUT_FILE),
    width("width", "N", "Width of the image, in pixels.", DEFAULT_OUTPUT_WIDTH)
{
    output.setShortName('o');
    width.setMinimum(1);
    addOption(mode);
    addOption(output);
    addOption(width);
}

// main
int main(int argc, char *argv[]) {
    Rasterizer2DOptions options;
    CommandLineParser parser("Rasterizer2DExample", "[options]");
    parser.setDescription("Draws lines or polygons and writes the image as PNG.");
    parser.enablePrintConfiguration();
    parser.addGroup(options);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if ( CommandLineParser::reportOutcome(parser, result, &exitCode) ) {
        return exitCode;    // help or configuration printed (0), errors (2)
    }
    // ... read options.getMode(), options.getOutputFile(), options.getWidth()
}
```

The parser does not copy the groups, so they must live as long as the parser.
A program with many groups (RenderPark's `RpkCommandLine`) keeps the parser,
the groups and the result together in one object.

### Adding an option or a group

1. Add the option as a private member of its group. Initialize it in the
   constructor with its name, value names, description (one or more
   sentences, ending with a period) and default value. Set its range, and
   call `addOption`.
2. Add a getter, or write the value in the group's `applyTo(...)`.
3. A new group is registered with `parser.addGroup`. A group that belongs to
   one module calls `setRequirement(selector, value)`, and its option names
   start with the selector value (§1).
4. Check the result:
   - `--help`: the option appears, and no line is wider than 79 columns.
   - `--print-configuration` shows the default value.
   - A wrong value exits with code 2.
5. Run `scripts/usageDocs.sh --refresh` and update the documents that give
   command lines (§7).

The parser reports declaration mistakes through `Logger` at `FATAL_ERROR`
when the group is registered. Examples are two options with the same name,
or a default value outside the range.

### Command lines written before this framework

A program whose users already have their own command lines (the games of
chocolate-doom: `-iwad doom.wad -file a.wad b.wad -warp 1 1 -turbo -2`) keeps
them with the extensions of this table. Each one is off until the program asks
for it, so the other programs keep the rules of §1. New programs follow §1 and
use none of them.

| The old command line | What the program calls |
|---|---|
| Names with a single dash (`-iwad`) | `option.setToolkitNative(false)` on each one |
| Names that are numbers (`-2`), or one letter | Nothing else: a single dash option of that name is found before the argument is taken as a number. Without such an option, `-2` is still an operand or a value |
| Values that can be missing (`-turbo`, `-turbo 150`) | `option.setOptionalValues(minimum, implied)`: the values after the first `minimum` ones end at the next option, and each missing one takes the text `implied`. The help writes them between brackets: `-turbo [PERCENT]` |
| Several files after one option (`-file a.wad b.wad`) | `FileListOption::takeFilesUntilNextOption()`. The help writes `-file FILE...`. `--print-configuration` writes the files after one option, and `--` before the operands when they would follow it |
| The first one wins when an option is repeated | `parser.setRepetitionPolicy(FIRST_OCCURRENCE_WINS)`. The others are ignored, values included, with a warning |
| Names in upper or lower case (`-IWAD`) | `parser.enableCaseInsensitiveNames()`, before `addGroup`. Values and one letter names stay exact |
| Unknown options do not stop the program | `parser.setUnknownOptionPolicy(WARN_ABOUT_UNKNOWN_OPTIONS)`: a warning, with the nearest name |

An optional value ends at the next option, known or not: an argument that
starts with a dash and is not a number, or that is the name of an option
(`-2`). A value that must be there is still taken by count.

## 4. Errors, warnings and exit codes

- **Errors:** an unknown option (the message suggests the nearest name, or
  gives the new one of an option declared with `addRenamedOption`), a
  missing value, a value that does not parse, that is out of range or that is
  not a choice, a missing required option, and a missing or extra operand.
- **Warning:** an option given in a group whose requirement is not met. The
  option has no effect. The extensions of §3 add two more.
- **Repeated option:** when an option is given twice, the last value wins
  (unless the program asks for `FIRST_OCCURRENCE_WINS`). A `FileListOption`
  keeps every one.
- **What `reportOutcome` prints and returns:**

  | Outcome | Output | Exit code |
  |---|---|---|
  | `--help` | Help, on standard output | 0 |
  | `--print-configuration` | Configuration, on standard output | 0 |
  | Errors | The diagnostics and `Try '<program> --help'.`, on standard error | 2 |
  | No errors | The warnings, if any; the program continues | — |

- **Errors the program finds after the parse** (for example a camera whose
  position and focus coincide) are added to the result's diagnostics before
  `reportOutcome` is called, so they exit with code 2 as well.
- **Xlib:** it defines a macro named `Status`, so the status enum is called
  `ParseStatus`. Any order of includes works.

## 5. Window system options and toolkits

`WindowSystemOptions(defaultWidth, defaultHeight, defaultTitle, withFont)` is
the group of `-display`, `-geometry`, `-title`, `-iconic` and, with
`withFont`, `-fn`. Its getters are:

- `getGeometry()`, `isGeometryGiven()`, `getWindowWidth()`,
  `getWindowHeight()`;
- `getTitle()`, `isIconic()`;
- `isDisplayGiven()`, `getDisplayName()`.

The defaults of `-geometry` are the window size the program had before.

Each window library has one adapter:

| Library | Adapter |
|---|---|
| Xt (Xaw, Motif) | `XtSystem::passWindowSystemOptions(options)`, then parse with `setUnknownOptionPolicy(KEEP_UNKNOWN_OPTIONS)`, `result.writeRemainingArguments(&argc, argv)` and `XtOpenDisplay`. Xt reads the window options and its own options (`-xrm`, `-bg`...). The program reports an argument that Xt leaves over as an unknown option (exit 2) |
| GLUT | `GlutSystem::initialize(programName, options)`, then `GlutSystem::createWindow(options)` |
| GLFW | `GlfwSystem::prepareInitialization(options)`, then `GlfwSystem::createWindow(options, ...)` |
| GTK 4 | `Gtk4System::prepareInitialization(options)` before `gtk_init`, then `Gtk4System::applyToWindow(window, options)`. GTK 4 cannot place a window, so the offsets of `-geometry` are ignored, with a warning |
| Xlib framebuffer | `XlibFramebuffer::open(options)` |
| OpenCV (`tangibleInterfaceServer`) | `OpenCVSystem` of that tool. It warns that `-display`, `-iconic` and negative offsets are not supported |

## 6. Tests

- **Package tests:** they are in
  `cpp/base/src/test/vsdk/toolkit/common/commandLineOptions`. They compare
  the help, the Markdown reference and the configuration of a sample program
  with the golden files of `etc/commandLineOptions`. Other tests cover the
  parsing rules of §1 and the diagnostics of §4. A change to the formatter changes the goldens on purpose, and
  the goldens are those of every port.
- **Every program:** `--help` exits 0, and an unknown option exits 2.
- **Programs that write files:** they write byte-identical outputs when
  their command lines are translated to the new names.
- **Windowed programs:** start them with
  `-geometry 400x300+50+60 -title test`, and check the size, place and title
  with `xwininfo` (under GTK 4, not the place).
- **RenderPark:** for every corpus script, `--print-configuration` with the
  new names gives the configuration of the old program, and the corpus images
  stay identical.

## 7. Documentation

- **READMEs:** the usage section of each C++ testsuite program's README is
  generated from its `--help`, between the marker lines that
  `scripts/usageDocs.sh` writes.
  - `scripts/usageDocs.sh --refresh` rewrites these sections. It needs the
    programs to be built.
  - `scripts/usageDocs.sh --check` compares them with the help. It also
    greps the documents that tell how to run a program for old option names.
- **RenderPark:** `scripts/usageDocs.sh` does the same with `doc/man.txt`.
- **Documents that give a command line** use the current names: no old
  spelling stays in a document that tells how to run something.

## 8. Ports

The C++ package is the reference. The Java (`vsdk.toolkit.common.commandLineOptions`),
TypeScript (same path) and Turbo C++ ports use the same class names, the same
option names and the same initial values, and produce the same help and
configuration texts byte for byte, checked against the goldens of
`etc/commandLineOptions`.

An option a port cannot run (threads, an OpenGL viewer, sockets, a C
locale) is not registered there, so it is an unknown option (exit 2), never
a silently ignored one.

### Java

- **Language:** Java 17. Errors are diagnostics, not exceptions, as in C++.
- **Out parameters** become one-element arrays:
  `CommandLineParser.reportOutcome(parser, result, int[] exitCode)`,
  `WindowGeometry.parse(String, WindowGeometry[])` and the value parsers of
  `CommandLineValueParser`.
- **Parsing:**
  - `parse(String[] args)` takes the arguments of `main`, without the
    program name.
  - `parse(int argc, String[] argv)` skips `argv[0]`.
  - `writeRemainingArguments` returns a new array, because Java cannot write
    back into `argv`.
- **Getter names:** Java methods are virtual, so a group subclass must not
  reuse a getter name of `CommandLineOptionGroup` (`getTitle`, `getName`...).
  `WindowSystemOptions` names its window title getter `getWindowTitle()` for
  that reason.
- **Choices and constants:**
  - Choice tables are `CommandLineChoice[]` arrays, with no count, whose
    values are enum ordinals.
  - Constants are private, with static getters.
- **Values:** `Vector2DdOption`, `Vector3DdOption` and `ColorRgbOption` return
  copies or immutable values. Numbers print through `Double.toString`
  (`1.0E-5`), which matches the goldens.
- **Help columns:** widths count characters where C++ counts bytes, so they
  differ only for non-ASCII text.
- **Window adapter:** `AwtSystem.applyWindowSystemOptions(Frame, options)`
  (`java/awt`) sets size, place, title and iconified state. `-display` is
  warned about and ignored, because AWT reads `DISPLAY` when the JVM starts.
  An AWT frame size includes its decorations, where GLUT gives the client
  size.
- **Run scripts:** the Gradle run scripts pass the arguments joined with `|`
  (`-PrunArgs`), and RenderPark passes them as one `--args` string split at
  blanks, so a value cannot contain blanks.

### TypeScript

- **Scope:** only Node programs take a command line. Browser programs have
  none, and their URL parameters are not part of this package. No
  TypeScript program has a window and a command line, so the window classes
  are not ported.
- **Signatures:**
  - `CommandLineChoice` is a class with getters.
  - `ChoiceOption` and `ChoiceListOption` take an array, with no count.
  - `ColorRgbOption` has one constructor with an optional default value.
  - `LongOption` holds a `bigint`.
  - `CommandLineValueParser` returns the value, or `null`, in place of out
    parameters.
- **Parsing:**
  - `parse(args)` takes the arguments without the program name.
  - `parseArgv(argv)` takes them with it.
  - `writeRemainingArguments` rewrites the array in place.
- **Ending the program:** `CommandLineParser.reportOutcome(parser, result)`
  returns the exit code, or `null` when the program goes on. A Node program
  then ends with `process.exit(code)`.
- **Field names:** private fields of a subclass collide at run time with
  fields of the same name in the framework. A group or option subclass must
  not declare fields named `name`, `title`, `options`,
  `requirementSelector`, `requirementValue`, `shortName`, `valueCount`,
  `minimumValueCount`, `impliedValue`, `valueNames`, `description`, `given`,
  `present`, `toolkitNative`, `passedToToolkit` or `required`.
- **Imports:** programs import the framework by its deep path
  (`@vitral/base/vsdk/toolkit/common/commandLineOptions/...`). It is not in
  the `index.ts` barrel of the base.
- **Output and numbers:**
  - The framework prints through `java/lang/_PlatformConsole` and sets
    properties through `_PlatformProperties`.
  - `StringBuilder.append` takes no numbers: append them as strings.
- **Workers:** RenderPark's workers do not parse `argv`. They receive the
  resolved values.

### Turbo C++

- **Language:** the C++98 subset of `turboc/README.md`: `BOOLEAN`
  values, anonymous enum constants, no namespaces and C casts.
- **Names:**
  - Identifiers and include guards have at most 31 significant characters;
    for example, the guard is `__COMMAND_LINE_STANDARD_OPTS__`.
  - The 8.3 file names are listed in `turboc/scripts/mappings_83.csv`.
- **Messages:** with no `String::format`, they are concatenated, with the
  same text.
- **Integers:** `int` has 16 bits under DOS, so a value that needs more bits
  is a `LongOption`.
- **DOS programs:** they have no window system options. The BGI and VGA
  programs are full screen and take `--video-mode NAME`.
- **X11 programs:** the window system options apply to the GLUT and Xt
  programs, through `GlutSystem::initialize`/`createWindow` and
  `XtSystem::passWindowSystemOptions`.
- **RenderPark:** `--threads`, the `parallel-jacobi` choice and
  `--visual-debugger` are not registered. The port keeps an extra
  `--scene-acceleration legacy` choice, for its own voxel grid.
