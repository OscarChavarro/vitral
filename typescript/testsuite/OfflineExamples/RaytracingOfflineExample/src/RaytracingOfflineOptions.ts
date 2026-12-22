import type { TriangleMeshAccelerationMethod } from "@vitral/base";
import { TriangleMeshAccelerationMethodUtil } from "@vitral/base";
import { ChoiceOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/ChoiceOption";
import { CommandLineChoice } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineChoice";
import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import type { CommandLineParseResult } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineParseResult";
import type { CommandLineParser } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineParser";
import { FileOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FileOption";
import { FlagOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FlagOption";

/**
The options of the offline raytracer; the scene is the operand of the
command line (`[options] [SCENE.ray]`)
*/
export class RaytracingOfflineOptions extends CommandLineOptionGroup {
    private static readonly DEFAULT_SCENE_FILE = "../../../../etc/geometry/mitscenes/balls.ray";
    private static readonly DEFAULT_OUTPUT_FILE_NAME = "./output.png";

    // Values are the codes of TriangleMeshAccelerationMethodUtil.fromCode, names those of its name()
    private static readonly MESH_ACCELERATION_METHODS: readonly CommandLineChoice[] = [
        new CommandLineChoice("bruteforce", 0, "No acceleration structure: every triangle is tested"),
        new CommandLineChoice("wald2007", 1, "Binned SAH bounding volume hierarchy"),
        new CommandLineChoice("voxel", 2, "Uniform grid (RenderPark's voxel grid)"),
    ];

    // Values are the bits of IndirectIlluminationModelUtil, names those of its name()
    private static readonly INDIRECT_ILLUMINATION_MODELS: readonly CommandLineChoice[] = [
        new CommandLineChoice("constantAmbient", 1, "Ambient coefficient of the material times the ambient lights"),
        new CommandLineChoice("none", 0, "No indirect illumination: only the direct lights"),
    ];

    private readonly output = new FileOption(
        "output",
        "Image file to write (.png, .ppm or .jpg); a .png name is written as .ppm when PNG export is " +
            "not available.",
        RaytracingOfflineOptions.DEFAULT_OUTPUT_FILE_NAME,
    );
    private readonly save = new FlagOption("save", "Write the image file (--no-save only renders).", true, true);
    private readonly parallel = new FlagOption("parallel", "Render the tiles in parallel.", false, false);
    private readonly meshAcceleration = new ChoiceOption(
        "mesh-acceleration",
        "METHOD",
        "Ray acceleration of the triangle meshes.",
        RaytracingOfflineOptions.MESH_ACCELERATION_METHODS,
        1,
    );
    private readonly statistics = new FlagOption(
        "statistics",
        "Count the rays and the work of the acceleration structures, and print a summary.",
        false,
        false,
    );
    private readonly indirectIllumination = new ChoiceOption(
        "indirect-illumination",
        "SCHEME",
        "Indirect illumination added to the direct lights.",
        RaytracingOfflineOptions.INDIRECT_ILLUMINATION_MODELS,
        1,
    );
    private readonly reference = new FileOption(
        "reference",
        "Image to compare the result with, pixel by pixel; the program ends with code 2 when they differ.",
        "",
    );
    private sceneFile: string = RaytracingOfflineOptions.DEFAULT_SCENE_FILE;

    public constructor() {
        super("raytracing", "Raytracing options");
        this.output.setShortName("o");
        this.addOption(this.output);
        this.addOption(this.save);
        this.addOption(this.parallel);
        this.addOption(this.meshAcceleration);
        this.addOption(this.statistics);
        this.addOption(this.indirectIllumination);
        this.addOption(this.reference);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    public configure(parser: CommandLineParser): void {
        parser.setDescription(
            "Renders the MIT scene SCENE.ray (by default etc/geometry/mitscenes/balls.ray) with the " +
                "VITRAL raytracer, without a window.",
        );
        parser.setOperandCount(0, 1);
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    /**
    Takes the scene from the operands of a parse that succeeded
    */
    public takeOperands(result: CommandLineParseResult): void {
        if (result.getOperandCount() > 0) {
            this.sceneFile = result.getOperand(0);
        }
    }

    public getSceneFile(): string {
        return this.sceneFile;
    }

    public getOutputFile(): string {
        return this.output.getValue();
    }

    public shouldSave(): boolean {
        return this.save.getValue();
    }

    public shouldUseParallelExecutor(): boolean {
        return this.parallel.getValue();
    }

    public shouldPrintStatistics(): boolean {
        return this.statistics.getValue();
    }

    public getMeshAccelerationMethod(): TriangleMeshAccelerationMethod {
        return TriangleMeshAccelerationMethodUtil.fromCode(this.meshAcceleration.getValue());
    }

    /** @return the bits of the indirect illumination schemes (see `IndirectIlluminationModelUtil`) */
    public getIndirectIlluminationModels(): number {
        return this.indirectIllumination.getValue();
    }

    /** @return the image to compare the result with, or an empty string */
    public getReferenceFile(): string {
        return this.reference.getValue();
    }
}
