import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import type { CommandLineParser } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineParser";
import { FileOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FileOption";

/**
The options of the program: the image file it writes
*/
export class WireframeOfflineOptions extends CommandLineOptionGroup {
    private static readonly DEFAULT_OUTPUT_FILE = "output.png";

    private readonly output = new FileOption(
        "output",
        "PNG image file to write.",
        WireframeOfflineOptions.DEFAULT_OUTPUT_FILE,
    );

    public constructor() {
        super("wireframeOffline", "Output options");
        this.output.setShortName("o");
        this.addOption(this.output);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    public configure(parser: CommandLineParser): void {
        parser.setDescription(
            "Draws the wireframe of etc/geometry/cow.obj and of an arrow, as seen by a fixed camera, and writes " +
                "the 640x480 image as PNG.",
        );
        parser.addGroup(this);
    }

    public getOutputFile(): string {
        return this.output.getValue();
    }
}
