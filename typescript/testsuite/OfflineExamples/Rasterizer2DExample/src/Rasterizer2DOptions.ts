import { ChoiceOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ChoiceOption";
import { CommandLineChoice } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineChoice";
import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import type { CommandLineParser } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineParser";
import { FileOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FileOption";
import { IntegerOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/IntegerOption";

/**
The options of the 2D rasterizer example: which drawing to make, and the
file and size of the image it writes
*/
export class Rasterizer2DOptions extends CommandLineOptionGroup {
    public static readonly LINE = 0;
    public static readonly POLYGON = 1;
    public static readonly SMOOTH = 2;

    private static readonly DEFAULT_OUTPUT_FILE = "output1.png";
    private static readonly DEFAULT_OUTPUT_WIDTH = 640;
    private static readonly DEFAULT_OUTPUT_HEIGHT = 480;
    private static readonly MODES: readonly CommandLineChoice[] = [
        new CommandLineChoice("line", Rasterizer2DOptions.LINE, "A star of red lines from the point (320, 240)"),
        new CommandLineChoice(
            "polygon",
            Rasterizer2DOptions.POLYGON,
            "A filled polygon with a hole, with a yellow border",
        ),
        new CommandLineChoice(
            "smooth",
            Rasterizer2DOptions.SMOOTH,
            "A polygon with a hole filled with interpolated vertex colors, over a test pattern",
        ),
    ];

    private readonly mode = new ChoiceOption(
        "mode",
        "MODE",
        "Drawing to make.",
        Rasterizer2DOptions.MODES,
        Rasterizer2DOptions.LINE,
    );
    private readonly output = new FileOption(
        "output",
        "PNG image file to write.",
        Rasterizer2DOptions.DEFAULT_OUTPUT_FILE,
    );
    private readonly width = new IntegerOption(
        "width",
        "N",
        "Width of the image, in pixels.",
        Rasterizer2DOptions.DEFAULT_OUTPUT_WIDTH,
    );
    private readonly height = new IntegerOption(
        "height",
        "N",
        "Height of the image, in pixels.",
        Rasterizer2DOptions.DEFAULT_OUTPUT_HEIGHT,
    );

    public constructor() {
        super("rasterizer2D", "Rasterizer options");
        this.output.setShortName("o");
        this.width.setMinimum(1);
        this.height.setMinimum(1);
        this.addOption(this.mode);
        this.addOption(this.output);
        this.addOption(this.width);
        this.addOption(this.height);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    public configure(parser: CommandLineParser): void {
        parser.setDescription("Draws lines or polygons with the VITRAL 2D rasterizer and writes the image as PNG.");
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    /** One of LINE, POLYGON and SMOOTH */
    public getMode(): number {
        return this.mode.getValue();
    }

    public getOutputFile(): string {
        return this.output.getValue();
    }

    public getWidth(): number {
        return this.width.getValue();
    }

    public getHeight(): number {
        return this.height.getValue();
    }
}
