import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { describe, expect, it } from "vitest";
import { StringBuilder } from "java/lang/StringBuilder.js";
import { ChoiceOption } from "vsdk/toolkit/common/commandLineOptions/ChoiceOption.js";
import { ColorRgbOption } from "vsdk/toolkit/common/commandLineOptions/ColorRgbOption.js";
import { CommandLineChoice } from "vsdk/toolkit/common/commandLineOptions/CommandLineChoice.js";
import { CommandLineHelpFormatter } from "vsdk/toolkit/common/commandLineOptions/CommandLineHelpFormatter.js";
import { CommandLineOptionGroup } from "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.js";
import { CommandLineParseResult } from "vsdk/toolkit/common/commandLineOptions/CommandLineParseResult.js";
import { CommandLineParser } from "vsdk/toolkit/common/commandLineOptions/CommandLineParser.js";
import { SampleProgram } from "./CommandLineSampleOptions.js";

/**
The golden texts are shared by the ports of VITRAL: every port must write
them byte for byte (doc/commandLineOptions.md)
*/
function readGolden(name: string): string {
    const path = fileURLToPath(new URL("../../../../../../../../etc/commandLineOptions/" + name, import.meta.url));
    return readFileSync(path, "utf8");
}

function parseSample(program: SampleProgram, args: readonly string[]): CommandLineParseResult {
    return program.getParser().parse(args);
}

class LongChoiceOptions extends CommandLineOptionGroup {
    private static readonly LONG_CHOICES: readonly CommandLineChoice[] = [
        new CommandLineChoice(
            "short",
            0,
            "A choice with a description that does not fit in the line of the help, so it is wrapped",
        ),
        new CommandLineChoice("a-longer-name", 1, "Fits"),
    ];
    private readonly mode = new ChoiceOption("mode", "MODE", "Mode.", LongChoiceOptions.LONG_CHOICES, 1);

    public constructor() {
        super("long", "Long options");
        this.addOption(this.mode);
    }
}

class VeryLongChoiceOptions extends CommandLineOptionGroup {
    private static readonly VERY_LONG_CHOICES: readonly CommandLineChoice[] = [
        new CommandLineChoice(
            "a-name-so-long-that-its-description-would-not-fit",
            0,
            "Described under its name, wrapped at the width of the help like any other text",
        ),
        new CommandLineChoice("short", 1, ""),
    ];
    private readonly mode = new ChoiceOption("mode", "MODE", "Mode.", VeryLongChoiceOptions.VERY_LONG_CHOICES, 1);

    public constructor() {
        super("long", "Long options");
        this.addOption(this.mode);
    }
}

class RequiredHelpOptions extends CommandLineOptionGroup {
    private static readonly REQUIRED_CHOICES: readonly CommandLineChoice[] = [
        new CommandLineChoice("one", 0, ""),
        new CommandLineChoice("two", 1, ""),
    ];
    private readonly method = new ChoiceOption("method", "METHOD", "Method.", RequiredHelpOptions.REQUIRED_CHOICES, 0);
    private readonly background = new ColorRgbOption("background", "R G B", "Background.");

    public constructor() {
        super("required", "Required options");
        this.method.setRequired();
        this.addOption(this.method);
        this.addOption(this.background);
    }
}

describe("CommandLineHelpFormatterTest", () => {
    it("HelpTextMatchesTheGolden", () => {
        // Arrange
        const program = new SampleProgram(false);
        const text = new StringBuilder();

        // Act
        CommandLineHelpFormatter.appendHelp(program.getParser(), text);

        // Assert
        expect(text.toString()).toBe(readGolden("sampleHelp.txt"));
    });

    it("MarkdownReferenceMatchesTheGolden", () => {
        // Arrange
        const program = new SampleProgram(false);
        const text = new StringBuilder();

        // Act
        CommandLineHelpFormatter.appendMarkdown(program.getParser(), text);

        // Assert
        expect(text.toString()).toBe(readGolden("sampleReference.md"));
    });

    it("ConfigurationMatchesTheGolden", () => {
        // Arrange
        const program = new SampleProgram(false);
        const args = [
            "--method",
            "path-tracing",
            "--width",
            "800",
            "--gamma",
            "2.2",
            "-o",
            "out file.png",
            "--no-backface-culling",
            "--with",
            "shadows,lights",
            "--camera-position",
            "1",
            "-2.5",
            "1e-7",
            "--overlay",
            "logo.png",
            "--overlay=frame 2.png",
            "--path-tracing-russian-roulette",
            "-display",
            ":0",
            "my scene.mgf",
        ];
        const text = new StringBuilder();

        // Act
        const result = parseSample(program, args);
        CommandLineHelpFormatter.appendConfiguration(program.getParser(), result, text);

        // Assert
        expect(result.getStatus()).toBe(CommandLineParseResult.OK);
        expect(text.toString()).toBe(readGolden("sampleConfiguration.txt"));
    });

    it("ConfigurationReadsBackToTheSameValues", () => {
        // Arrange: the printed configuration (with no quoted values), split at the spaces
        const program = new SampleProgram(false);
        const args = [
            "--method",
            "path-tracing",
            "--gamma",
            "0.30000000000000004",
            "--seed",
            "-3",
            "--white-point",
            "0.1",
            "0.2",
            "--title-text",
            "plain",
            "scene",
        ];
        const text = new StringBuilder();
        const result = parseSample(program, args);
        CommandLineHelpFormatter.appendConfiguration(program.getParser(), result, text);
        const words = text
            .toString()
            .split(/[ \n\\]/)
            .filter((word) => word.length > 0);
        words.shift();
        const again = new SampleProgram(false);

        // Act
        const againResult = again.getParser().parse(words);

        // Assert
        expect(againResult.getStatus()).toBe(CommandLineParseResult.OK);
        expect(again.getGeneral().getGamma().getValue()).toBe(0.30000000000000004);
        expect(again.getGeneral().getSeed().getValue()).toBe(-3n);
        expect(again.getGeneral().getWhitePoint().getValue().y()).toBe(0.2);
        expect(again.getGeneral().getMethod().getValue()).toBe(1);
        expect(again.getPathTracing().getSamplesPerPixel().getValue()).toBe(16);
    });

    it("ChoiceDescriptionsAreWrapped", () => {
        // Arrange
        const options = new LongChoiceOptions();
        const parser = new CommandLineParser("long", "");
        parser.addGroup(options);
        const text = new StringBuilder();

        // Act
        CommandLineHelpFormatter.appendHelp(parser, text);

        // Assert
        const expected =
            "  --mode MODE\n" +
            "      Mode. Default: a-longer-name.\n" +
            "        short          A choice with a description that does not fit in the\n" +
            "                       line of the help, so it is wrapped\n" +
            "        a-longer-name  Fits\n";
        expect(text.toString().endsWith(expected)).toBe(true);
    });

    it("ChoiceDescriptionsGoUnderVeryLongNames", () => {
        // Arrange
        const options = new VeryLongChoiceOptions();
        const parser = new CommandLineParser("long", "");
        parser.addGroup(options);
        const text = new StringBuilder();

        // Act
        CommandLineHelpFormatter.appendHelp(parser, text);

        // Assert
        const expected =
            "  --mode MODE\n" +
            "      Mode. Default: short.\n" +
            "        a-name-so-long-that-its-description-would-not-fit\n" +
            "            Described under its name, wrapped at the width of the help like any\n" +
            "            other text\n" +
            "        short\n";
        expect(text.toString().endsWith(expected)).toBe(true);
    });

    it("RequiredOptionsAndNoDefault", () => {
        // Arrange
        const options = new RequiredHelpOptions();
        const parser = new CommandLineParser("required", "");
        parser.addGroup(options);
        const text = new StringBuilder();

        // Act
        CommandLineHelpFormatter.appendHelp(parser, text);

        // Assert
        const expected =
            "  --method METHOD\n" +
            "      Method. Required.\n" +
            "        one\n" +
            "        two\n" +
            "  --background R G B\n" +
            "      Background.\n";
        expect(text.toString().endsWith(expected)).toBe(true);
    });
});
