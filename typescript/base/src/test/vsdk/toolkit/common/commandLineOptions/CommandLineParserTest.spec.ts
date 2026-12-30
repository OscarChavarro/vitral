import { afterEach, describe, expect, it, vi } from "vitest";
import { StringBuilder } from "java/lang/StringBuilder.js";
import { System } from "java/lang/System.js";
import { ChoiceOption } from "vsdk/toolkit/common/commandLineOptions/ChoiceOption.js";
import { ColorRgbOption } from "vsdk/toolkit/common/commandLineOptions/ColorRgbOption.js";
import { CommandLineChoice } from "vsdk/toolkit/common/commandLineOptions/CommandLineChoice.js";
import { CommandLineHelpFormatter } from "vsdk/toolkit/common/commandLineOptions/CommandLineHelpFormatter.js";
import { CommandLineOptionGroup } from "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.js";
import { CommandLineParseResult } from "vsdk/toolkit/common/commandLineOptions/CommandLineParseResult.js";
import { CommandLineParser } from "vsdk/toolkit/common/commandLineOptions/CommandLineParser.js";
import { CommandLineValueParser } from "vsdk/toolkit/common/commandLineOptions/CommandLineValueParser.js";
import { DoubleOption } from "vsdk/toolkit/common/commandLineOptions/DoubleOption.js";
import { FileListOption } from "vsdk/toolkit/common/commandLineOptions/FileListOption.js";
import { FileOption } from "vsdk/toolkit/common/commandLineOptions/FileOption.js";
import { FlagOption } from "vsdk/toolkit/common/commandLineOptions/FlagOption.js";
import { IntegerOption } from "vsdk/toolkit/common/commandLineOptions/IntegerOption.js";
import { Vector2DdOption } from "vsdk/toolkit/common/commandLineOptions/Vector2DdOption.js";
import { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.js";
import { SampleGeneralOptions, SampleProgram, SampleWindowOptions } from "./CommandLineSampleOptions.js";

/**
Parses the arguments (without the program name) with a new sample program
*/
function parseSample(program: SampleProgram, args: readonly string[]): CommandLineParseResult {
    return program.getParser().parse(args);
}

function hasMessageContaining(result: CommandLineParseResult, text: string): boolean {
    const diagnostics = result.getDiagnostics();
    for (let i = 0; i < diagnostics.size(); i++) {
        if (diagnostics.getMessage(i).includes(text)) {
            return true;
        }
    }
    return false;
}

/**
Options bounded only below
*/
class MinimumOptions extends CommandLineOptionGroup {
    private readonly count = new IntegerOption("count", "N", "A count.", 1);
    private readonly length = new DoubleOption("length", "LENGTH", "A length.", 0.0);

    public constructor() {
        super("minimum", "Minimum options");
        this.count.setMinimum(1);
        this.length.setMinimum(0.0);
        this.addOption(this.count);
        this.addOption(this.length);
    }

    public getCount(): number {
        return this.count.getValue();
    }
}

/**
A required choice and a color without a default value
*/
class RequiredOptions extends CommandLineOptionGroup {
    private static readonly MODES: readonly CommandLineChoice[] = [
        new CommandLineChoice("first", 0, "First"),
        new CommandLineChoice("second", 1, "Second"),
    ];
    private readonly mode = new ChoiceOption("mode", "MODE", "Mode.", RequiredOptions.MODES, 0);
    private readonly background = new ColorRgbOption("background", "R G B", "Background; none by default.");

    public constructor() {
        super("required", "Required options");
        this.mode.setRequired();
        this.background.setRange(0.0, 1.0);
        this.addOption(this.mode);
        this.addOption(this.background);
    }

    public hasBackground(): boolean {
        return this.background.hasValue();
    }
}

/**
The options of a program written before this framework: a single dash, names
that are numbers, optional values and lists of files
*/
class LegacyOptions extends CommandLineOptionGroup {
    public readonly wad = new FileOption("wad", "Main file.", null);
    public readonly files = new FileListOption("file", "Files to add.");
    public readonly warp = new Vector2DdOption("warp", "EPISODE MAP", "Where to start.", new Vector2Dd(1.0, 1.0));
    public readonly turbo = new IntegerOption("turbo", "PERCENT", "Speed of the player.", 100);
    public readonly skill = new IntegerOption("skill", "N", "Skill.", 3);
    public readonly quiet = new FlagOption("quiet", "Write nothing.", false, false);
    public readonly doubleSize = new FlagOption("2", "Double size.", false, false);

    public constructor() {
        super("legacy", "Legacy options");
        this.files.takeFilesUntilNextOption();
        this.warp.setOptionalValues(1, "1");
        this.turbo.setOptionalValues(0, "200");
        const options = [this.wad, this.files, this.warp, this.turbo, this.skill, this.quiet, this.doubleSize];
        for (const option of options) {
            option.setToolkitNative(false);
            this.addOption(option);
        }
    }
}

/**
One list of files, the last option that the configuration writes
*/
class OpenEndedOptions extends CommandLineOptionGroup {
    public constructor() {
        super("files", "Files");
        const files = new FileListOption("file", "Files to add.");
        files.setToolkitNative(false);
        files.takeFilesUntilNextOption();
        this.addOption(files);
    }
}

function parseLegacy(
    parser: CommandLineParser,
    options: LegacyOptions,
    args: readonly string[],
): CommandLineParseResult {
    parser.setOperandCount(0, CommandLineParser.UNLIMITED_OPERANDS);
    parser.addGroup(options);
    return parser.parse(args);
}

describe("CommandLineParserTest", () => {
    afterEach(() => {
        vi.restoreAllMocks();
    });

    it("DefaultsWhenNothingIsGiven", () => {
        // Arrange
        const program = new SampleProgram(false);

        // Act
        const result = parseSample(program, ["scene.mgf"]);

        // Assert
        expect(result.getStatus()).toBe(CommandLineParseResult.OK);
        expect(result.getOperandCount()).toBe(1);
        expect(result.getOperand(0)).toBe("scene.mgf");
        expect(program.getGeneral().getWidth().getValue()).toBe(640);
        expect(program.getGeneral().getWidth().isGiven()).toBe(false);
        expect(program.getGeneral().getCulling().getValue()).toBe(true);
        expect(program.getGeneral().getOutput().hasValue()).toBe(false);
        expect(program.getGeneral().getMethod().getValue()).toBe(0);
    });

    it("ValuesBySeparateArgumentsAndAfterEquals", () => {
        // Arrange
        const program = new SampleProgram(false);
        const args = [
            "--width",
            "800",
            "--gamma=2.2",
            "--camera-position",
            "1",
            "-2.5",
            "3e2",
            "--white-point=0.31,0.33",
            "-o",
            "out.png",
            "--seed",
            "-7",
            "scene.mgf",
        ];

        // Act
        const result = parseSample(program, args);

        // Assert: a negative number after an option that takes values is a value
        const general = program.getGeneral();
        expect(result.getStatus()).toBe(CommandLineParseResult.OK);
        expect(general.getWidth().getValue()).toBe(800);
        expect(general.getWidth().isGiven()).toBe(true);
        expect(general.getGamma().getValue()).toBe(2.2);
        expect(general.getCameraPosition().getValue().x()).toBe(1.0);
        expect(general.getCameraPosition().getValue().y()).toBe(-2.5);
        expect(general.getCameraPosition().getValue().z()).toBe(300.0);
        expect(general.getWhitePoint().getValue().x()).toBe(0.31);
        expect(general.getWhitePoint().getValue().y()).toBe(0.33);
        expect(general.getOutput().getValue()).toBe("out.png");
        expect(general.getSeed().getValue()).toBe(-7n);
        expect(result.getOperandCount()).toBe(1);
    });

    it("FlagsAndNegatedFlags", () => {
        // Arrange
        const program = new SampleProgram(false);

        // Act
        const result = parseSample(program, ["--verbose", "--no-backface-culling", "scene.mgf"]);

        // Assert
        expect(result.getStatus()).toBe(CommandLineParseResult.OK);
        expect(program.getGeneral().getVerbose().getValue()).toBe(true);
        expect(program.getGeneral().getCulling().getValue()).toBe(false);
        expect(program.getGeneral().getCulling().isGiven()).toBe(true);
    });

    it("LastOccurrenceWins", () => {
        // Arrange
        const program = new SampleProgram(false);
        const args = ["--no-backface-culling", "--backface-culling", "--width", "10", "--width", "20", "scene.mgf"];

        // Act
        parseSample(program, args);

        // Assert
        expect(program.getGeneral().getCulling().getValue()).toBe(true);
        expect(program.getGeneral().getWidth().getValue()).toBe(20);
    });

    it("ChoicesAreExactAndListed", () => {
        // Arrange
        const program = new SampleProgram(false);
        const other = new SampleProgram(false);

        // Act
        const goodResult = parseSample(program, ["--method", "gauss-seidel", "scene.mgf"]);
        const badResult = parseSample(other, ["--method", "gauss", "scene.mgf"]);

        // Assert
        expect(goodResult.getStatus()).toBe(CommandLineParseResult.OK);
        expect(program.getGeneral().getMethod().getValue()).toBe(2);
        expect(badResult.getStatus()).toBe(CommandLineParseResult.ERROR_FOUND);
        expect(
            hasMessageContaining(
                badResult,
                "option '--method': 'gauss' is not one of ray-casting, path-tracing, gauss-seidel",
            ),
        ).toBe(true);
    });

    it("ChoiceListTakesCommaSeparatedNames", () => {
        // Arrange
        const program = new SampleProgram(false);
        const twice = new SampleProgram(false);

        // Act
        const result = parseSample(program, ["--with", "textures,lights", "scene.mgf"]);
        const repeatedResult = parseSample(twice, ["--with=lights,lights", "scene.mgf"]);

        // Assert
        const features = program.getGeneral().getFeatures();
        expect(result.getStatus()).toBe(CommandLineParseResult.OK);
        expect(features.getValueListSize()).toBe(2);
        expect(features.getValueAt(0)).toBe(2);
        expect(features.getValueAt(1)).toBe(0);
        expect(features.containsValue(1)).toBe(false);
        expect(hasMessageContaining(repeatedResult, "'lights' is given twice")).toBe(true);
    });

    it("FileListAddsAFileEachTime", () => {
        // Arrange
        const program = new SampleProgram(false);
        const withoutFiles = new SampleProgram(false);
        const withoutValue = new SampleProgram(false);
        const args = ["--overlay", "b.png", "--width", "800", "--overlay=a b.png", "--overlay", "b.png", "scene.mgf"];

        // Act
        const result = parseSample(program, args);
        const noneResult = parseSample(withoutFiles, ["scene.mgf"]);
        const missingResult = parseSample(withoutValue, ["scene.mgf", "--overlay"]);

        // Assert
        const overlays = program.getGeneral().getOverlays();
        expect(result.getStatus()).toBe(CommandLineParseResult.OK);
        expect(overlays.isGiven()).toBe(true);
        expect(overlays.getValueListSize()).toBe(3);
        expect(overlays.getValueAt(0)).toBe("b.png");
        expect(overlays.getValueAt(1)).toBe("a b.png");
        expect(overlays.getValueAt(2)).toBe("b.png");
        expect(noneResult.getStatus()).toBe(CommandLineParseResult.OK);
        expect(withoutFiles.getGeneral().getOverlays().hasValue()).toBe(false);
        expect(withoutFiles.getGeneral().getOverlays().getValueListSize()).toBe(0);
        expect(hasMessageContaining(missingResult, "option '--overlay' needs 1 value (FILE)")).toBe(true);
    });

    it("BadValuesAreErrors", () => {
        // Arrange
        const program = new SampleProgram(false);
        const args = [
            "--width",
            "abc",
            "--gamma",
            "20",
            "--background-color",
            "0.5",
            "x",
            "0",
            "--seed",
            "1.5",
            "scene.mgf",
        ];

        // Act
        const result = parseSample(program, args);

        // Assert
        expect(result.getStatus()).toBe(CommandLineParseResult.ERROR_FOUND);
        expect(result.getDiagnostics().getErrorCount()).toBe(4);
        expect(hasMessageContaining(result, "option '--width': 'abc' is not an integer")).toBe(true);
        expect(hasMessageContaining(result, "option '--gamma': 20 is outside [0.1, 10.0]")).toBe(true);
        expect(hasMessageContaining(result, "option '--background-color': 'x' is not a number")).toBe(true);
        expect(hasMessageContaining(result, "option '--seed': '1.5' is not an integer")).toBe(true);
        expect(program.getGeneral().getWidth().getValue()).toBe(640);
    });

    it("MissingValuesAreErrors", () => {
        // Arrange
        const program = new SampleProgram(false);
        const attached = new SampleProgram(false);

        // Act
        const result = parseSample(program, ["scene.mgf", "--camera-position", "1", "2"]);
        const attachedResult = parseSample(attached, ["--camera-position=1,2", "--verbose=yes", "scene.mgf"]);

        // Assert
        expect(result.getStatus()).toBe(CommandLineParseResult.ERROR_FOUND);
        expect(hasMessageContaining(result, "option '--camera-position' needs 3 values (X Y Z)")).toBe(true);
        expect(
            hasMessageContaining(
                attachedResult,
                "option '--camera-position' needs 3 values separated by commas (X Y Z)",
            ),
        ).toBe(true);
        expect(hasMessageContaining(attachedResult, "option '--verbose' takes no value")).toBe(true);
    });

    it("UnknownOptionSuggestsTheNearestName", () => {
        // Arrange
        const program = new SampleProgram(false);

        // Act
        const result = parseSample(program, ["--camera-postion", "1", "2", "3", "--colour", "scene.mgf"]);

        // Assert: the values of an unknown option become operands, also reported
        expect(result.getStatus()).toBe(CommandLineParseResult.ERROR_FOUND);
        expect(
            hasMessageContaining(result, "unknown option '--camera-postion'; did you mean '--camera-position'?"),
        ).toBe(true);
        expect(hasMessageContaining(result, "unknown option '--colour'")).toBe(true);
        expect(hasMessageContaining(result, "unknown option '--colour';")).toBe(false);
    });

    it("NoAbbreviations", () => {
        // Arrange
        const program = new SampleProgram(false);

        // Act
        const result = parseSample(program, ["--wid", "10", "scene.mgf"]);

        // Assert
        expect(result.getStatus()).toBe(CommandLineParseResult.ERROR_FOUND);
        expect(hasMessageContaining(result, "unknown option '--wid'")).toBe(true);
    });

    it("OperandsCountAndDoubleDash", () => {
        // Arrange
        const missing = new SampleProgram(false);
        const extra = new SampleProgram(false);
        const dashed = new SampleProgram(false);
        const negative = new SampleProgram(false);

        // Act
        const missingResult = parseSample(missing, []);
        const extraResult = parseSample(extra, ["a.mgf", "b.mgf"]);
        const dashedResult = parseSample(dashed, ["--", "--width"]);
        const negativeResult = parseSample(negative, ["-5"]);

        // Assert
        expect(hasMessageContaining(missingResult, "missing operand (usage: sample [options] SCENE)")).toBe(true);
        expect(hasMessageContaining(extraResult, "unexpected operand 'b.mgf'")).toBe(true);
        expect(dashedResult.getStatus()).toBe(CommandLineParseResult.OK);
        expect(dashedResult.getOperand(0)).toBe("--width");
        expect(negativeResult.getStatus()).toBe(CommandLineParseResult.OK);
        expect(negativeResult.getOperand(0)).toBe("-5");
    });

    it("GroupRequirementGivesAWarning", () => {
        // Arrange
        const program = new SampleProgram(false);
        const selected = new SampleProgram(false);

        // Act
        const result = parseSample(program, ["--path-tracing-samples-per-pixel", "4", "scene.mgf"]);
        const selectedResult = parseSample(selected, [
            "--method",
            "path-tracing",
            "--path-tracing-samples-per-pixel",
            "4",
            "scene.mgf",
        ]);

        // Assert
        expect(result.getStatus()).toBe(CommandLineParseResult.OK);
        expect(result.getDiagnostics().getWarningCount()).toBe(1);
        expect(
            hasMessageContaining(
                result,
                "option '--path-tracing-samples-per-pixel' has no effect: it applies only with --method path-tracing",
            ),
        ).toBe(true);
        expect(program.getPathTracing().isApplicable()).toBe(false);
        expect(selected.getPathTracing().isApplicable()).toBe(true);
        expect(selectedResult.getDiagnostics().size()).toBe(0);
    });

    it("HelpWinsOverErrors", () => {
        // Arrange
        const program = new SampleProgram(false);

        // Act
        const result = parseSample(program, ["--width", "abc", "-h"]);

        // Assert
        expect(result.getStatus()).toBe(CommandLineParseResult.HELP_REQUESTED);
    });

    it("PrintConfigurationRequest", () => {
        // Arrange
        const program = new SampleProgram(false);

        // Act
        const result = parseSample(program, ["--print-configuration", "scene.mgf"]);

        // Assert
        expect(result.getStatus()).toBe(CommandLineParseResult.CONFIGURATION_REQUESTED);
    });

    it("ToolkitNativeOptions", () => {
        // Arrange
        const program = new SampleProgram(false);

        // Act
        const result = parseSample(program, ["-display", ":1", "-iconic", "scene.mgf"]);

        // Assert
        expect(result.getStatus()).toBe(CommandLineParseResult.OK);
        expect(program.getWindow().getDisplay().getValue()).toBe(":1");
        expect(program.getWindow().getIconic().getValue()).toBe(true);
        expect(result.getKeptArgumentCount()).toBe(0);
    });

    it("KeepPolicyWritesTheToolkitArgumentsBack", () => {
        // Arrange: an Xt program takes no operands and lets Xt read the window options
        const window = new SampleWindowOptions(true);
        const general = new SampleGeneralOptions();
        const parser = new CommandLineParser("xprogram", "[options]");
        parser.setUnknownOptionPolicy(CommandLineParser.KEEP_UNKNOWN_OPTIONS);
        parser.addGroup(general);
        parser.addGroup(window);
        const argv = ["xprogram", "-xrm", "*background: red", "--width", "12", "-display", ":2", "--verbose"];

        // Act
        const result = parser.parseArgv(argv);
        result.writeRemainingArguments(argv);

        // Assert
        expect(result.getStatus()).toBe(CommandLineParseResult.OK);
        expect(general.getWidth().getValue()).toBe(12);
        expect(general.getVerbose().getValue()).toBe(true);
        expect(window.getDisplay().getValue()).toBe(":2");
        expect(argv).toEqual(["xprogram", "-xrm", "*background: red", "-display", ":2"]);
    });

    it("SystemPropertiesWhenEnabled", () => {
        // Arrange
        const general = new SampleGeneralOptions();
        const parser = new CommandLineParser("properties", "");
        parser.enableSystemProperties();
        parser.addGroup(general);

        // Act
        const result = parser.parse(["-Dvitral.commandLineTest=on", "-Dvitral.commandLineFlag"]);

        // Assert
        expect(result.getStatus()).toBe(CommandLineParseResult.OK);
        expect(System.getProperty("vitral.commandLineTest")).toBe("on");
        expect(System.getProperty("vitral.commandLineFlag")).toBe("true");
    });

    it("ReportOutcomeExitCodes", () => {
        // Arrange
        vi.spyOn(process.stderr, "write").mockImplementation(() => true);
        const bad = new SampleProgram(false);
        const good = new SampleProgram(false);

        // Act
        const badResult = parseSample(bad, ["--wrong", "scene.mgf"]);
        const goodResult = parseSample(good, ["scene.mgf"]);
        const badExit = CommandLineParser.reportOutcome(bad.getParser(), badResult);
        const goodExit = CommandLineParser.reportOutcome(good.getParser(), goodResult);

        // Assert: a program that must stop gets its exit code, one that goes on gets null
        expect(badExit).toBe(2);
        expect(goodExit).toBe(null);
    });

    it("MinimumWithoutMaximum", () => {
        // Arrange
        const options = new MinimumOptions();
        const parser = new CommandLineParser("minimum", "");
        parser.addGroup(options);

        // Act
        const result = parser.parse(["--count", "2000000000", "--length=-0.5"]);

        // Assert
        expect(options.getCount()).toBe(2000000000);
        expect(result.getDiagnostics().getErrorCount()).toBe(1);
        expect(hasMessageContaining(result, "option '--length': -0.5 is less than 0.0")).toBe(true);
    });

    it("RequiredOptionAndOptionalColor", () => {
        // Arrange
        const missing = new RequiredOptions();
        const missingParser = new CommandLineParser("required", "");
        missingParser.addGroup(missing);
        const given = new RequiredOptions();
        const givenParser = new CommandLineParser("required", "");
        givenParser.addGroup(given);

        // Act
        const missingResult = missingParser.parse([]);
        const givenResult = givenParser.parse(["--mode=second", "--background=0,0.5,1"]);

        // Assert
        expect(missingResult.getStatus()).toBe(CommandLineParseResult.ERROR_FOUND);
        expect(hasMessageContaining(missingResult, "missing required option '--mode'")).toBe(true);
        expect(missing.hasBackground()).toBe(false);
        expect(givenResult.getStatus()).toBe(CommandLineParseResult.OK);
        expect(given.hasBackground()).toBe(true);
    });

    it("RequiredOptionWithBadValueIsNotMissing", () => {
        // Arrange
        const options = new RequiredOptions();
        const parser = new CommandLineParser("required", "");
        parser.addGroup(options);

        // Act
        const result = parser.parse(["--mode", "third"]);

        // Assert
        expect(result.getStatus()).toBe(CommandLineParseResult.ERROR_FOUND);
        expect(result.getDiagnostics().getErrorCount()).toBe(1);
        expect(hasMessageContaining(result, "missing required option")).toBe(false);
    });

    it("OptionalValuesEndAtTheNextOption", () => {
        // Arrange
        const oneValue = new LegacyOptions();
        const allValues = new LegacyOptions();
        const atTheEnd = new LegacyOptions();
        const missing = new LegacyOptions();

        // Act
        const oneResult = parseLegacy(new CommandLineParser("legacy", ""), oneValue, [
            "-warp",
            "5",
            "-turbo",
            "-skill",
            "4",
        ]);
        const allResult = parseLegacy(new CommandLineParser("legacy", ""), allValues, [
            "-turbo",
            "-50",
            "-warp",
            "2",
            "-3",
            "rest",
        ]);
        const endResult = parseLegacy(new CommandLineParser("legacy", ""), atTheEnd, ["-turbo"]);
        const missingResult = parseLegacy(new CommandLineParser("legacy", ""), missing, ["-warp"]);

        // Assert
        expect(oneResult.getStatus()).toBe(CommandLineParseResult.OK);
        expect(oneValue.warp.getValue().x()).toBe(5.0);
        expect(oneValue.warp.getValue().y()).toBe(1.0);
        expect(oneValue.turbo.getValue()).toBe(200);
        expect(oneValue.skill.getValue()).toBe(4);
        expect(allResult.getStatus()).toBe(CommandLineParseResult.OK);
        expect(allValues.turbo.getValue()).toBe(-50);
        expect(allValues.warp.getValue().y()).toBe(-3.0);
        expect(allResult.getOperandCount()).toBe(1);
        expect(endResult.getStatus()).toBe(CommandLineParseResult.OK);
        expect(atTheEnd.turbo.getValue()).toBe(200);
        expect(hasMessageContaining(missingResult, "option '-warp' needs at least 1 value (EPISODE MAP)")).toBe(true);
    });

    it("OpenEndedFileListTakesFilesUpToTheNextOption", () => {
        // Arrange
        const options = new LegacyOptions();
        const args = ["-file", "a.wad", "b.wad", "-2", "c.wad", "-file", "d.wad", "--", "e.wad"];

        // Act
        const result = parseLegacy(new CommandLineParser("legacy", ""), options, args);

        // Assert
        expect(result.getStatus()).toBe(CommandLineParseResult.OK);
        expect(options.files.getValueListSize()).toBe(3);
        expect(options.files.getValueAt(1)).toBe("b.wad");
        expect(options.files.getValueAt(2)).toBe("d.wad");
        expect(options.doubleSize.getValue()).toBe(true);
        expect(result.getOperandCount()).toBe(2);
    });

    it("FirstOccurrenceWins", () => {
        // Arrange
        const options = new LegacyOptions();
        const lastOptions = new LegacyOptions();
        const parser = new CommandLineParser("legacy", "");
        parser.setRepetitionPolicy(CommandLineParser.FIRST_OCCURRENCE_WINS);
        const args = "-skill 2 -file a.wad b.wad -quiet -skill 4 -quiet -file c.wad d.wad".split(" ");

        // Act
        const result = parseLegacy(parser, options, args);
        const lastResult = parseLegacy(new CommandLineParser("legacy", ""), lastOptions, args);

        // Assert
        const message = "option '-skill' is given several times: only the first one counts";
        expect(result.getStatus()).toBe(CommandLineParseResult.OK);
        expect(options.skill.getValue()).toBe(2);
        expect(options.files.getValueListSize()).toBe(2);
        expect(result.getOperandCount()).toBe(0);
        expect(result.getDiagnostics().size()).toBe(2);
        expect(hasMessageContaining(result, message)).toBe(true);
        expect(lastOptions.skill.getValue()).toBe(4);
        expect(lastOptions.files.getValueListSize()).toBe(4);
        expect(lastResult.getDiagnostics().size()).toBe(0);
    });

    it("CaseInsensitiveNamesOnlyWhenEnabled", () => {
        // Arrange
        const options = new LegacyOptions();
        const parser = new CommandLineParser("legacy", "");
        parser.enableCaseInsensitiveNames();
        const args = ["-WAD", "Doom.WAD", "-Skill", "5"];

        // Act
        const result = parseLegacy(parser, options, args);
        const exactResult = parseLegacy(new CommandLineParser("legacy", ""), new LegacyOptions(), args);

        // Assert
        expect(result.getStatus()).toBe(CommandLineParseResult.OK);
        expect(options.wad.getValue()).toBe("Doom.WAD");
        expect(options.skill.getValue()).toBe(5);
        expect(exactResult.getStatus()).toBe(CommandLineParseResult.ERROR_FOUND);
    });

    it("UnknownOptionsCanBeWarnings", () => {
        // Arrange
        const options = new LegacyOptions();
        const parser = new CommandLineParser("legacy", "");
        parser.setUnknownOptionPolicy(CommandLineParser.WARN_ABOUT_UNKNOWN_OPTIONS);

        // Act
        const result = parseLegacy(parser, options, ["-quite", "-skill", "1", "-3"]);

        // Assert: a number that is not the name of an option is an operand
        expect(result.getStatus()).toBe(CommandLineParseResult.OK);
        expect(result.getDiagnostics().getErrorCount()).toBe(0);
        expect(hasMessageContaining(result, "unknown option '-quite'; did you mean '-quiet'?")).toBe(true);
        expect(options.skill.getValue()).toBe(1);
        expect(result.getOperandCount()).toBe(1);
    });

    it("LegacyOptionsInTheHelpAndTheConfiguration", () => {
        // Arrange
        const parser = new CommandLineParser("legacy", "");
        const help = new StringBuilder();
        const configuration = new StringBuilder();
        const filesParser = new CommandLineParser("files", "");
        filesParser.setOperandCount(0, 1);
        filesParser.addGroup(new OpenEndedOptions());
        const args = ["operand", "-file", "a b.wad", "c.wad"];

        // Act
        parseLegacy(parser, new LegacyOptions(), args);
        CommandLineHelpFormatter.appendHelp(parser, help);
        const result = filesParser.parse(args);
        CommandLineHelpFormatter.appendConfiguration(filesParser, result, configuration);

        // Assert
        const text = help.toString();
        expect(text).toContain("  -file FILE...\n");
        expect(text).toContain("Takes every file up to the next option.\n");
        expect(text).toContain("  -warp EPISODE [MAP]\n");
        expect(text).toContain("  -turbo [PERCENT]\n");
        expect(configuration.toString()).toBe("files \\\n    -file 'a b.wad' c.wad \\\n    -- \\\n    operand\n");
    });
});

describe("CommandLineValueParserTest", () => {
    it("WholeTextNumbers", () => {
        expect(CommandLineValueParser.parseInteger("-42")).toBe(-42);
        expect(CommandLineValueParser.parseInteger("42x")).toBe(null);
        expect(CommandLineValueParser.parseInteger("")).toBe(null);
        expect(CommandLineValueParser.parseInteger(" 1")).toBe(null);
        expect(CommandLineValueParser.parseInteger("4294967296")).toBe(null);
        expect(CommandLineValueParser.parseLong("4294967296")).toBe(4294967296n);
        expect(CommandLineValueParser.parseDouble("1e-7")).toBe(1e-7);
        expect(CommandLineValueParser.parseDouble("8.16")).toBe(8.16);
        expect(CommandLineValueParser.parseDouble("nan")).toBe(null);
        expect(CommandLineValueParser.parseDouble("inf")).toBe(null);
        expect(CommandLineValueParser.parseDouble("0x10")).toBe(null);
        expect(CommandLineValueParser.parseDouble("1.5 ")).toBe(null);
    });
});
