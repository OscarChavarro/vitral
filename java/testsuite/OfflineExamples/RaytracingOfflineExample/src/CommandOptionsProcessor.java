import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleMeshAccelerationMethod;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleMeshAccelerationMethodUtil;

final class CommandOptionsProcessor {
    private static final String DEFAULT_SCENE_FILE =
        "../../../../etc/geometry/mitscenes/balls.ray";
    private static final String DEFAULT_OUTPUT_FILE_NAME = "./output.png";

    private String sceneFile = DEFAULT_SCENE_FILE;
    private String outputFile = DEFAULT_OUTPUT_FILE_NAME;
    private boolean save = true;
    private boolean parallel = false;
    private boolean statistics = false;
    private boolean showHelp = false;
    private TriangleMeshAccelerationMethod meshAccelerationMethod =
        TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH;

    private CommandOptionsProcessor()
    {
    }

    static CommandOptionsProcessor process(String[] args)
    {
        CommandOptionsProcessor options = new CommandOptionsProcessor();
        int positionalCount = 0;

        for ( int i = 0; i < args.length; i++ ) {
            String arg = args[i];
            if ( "nosave".equals(arg) || "--nosave".equals(arg) || "-n".equals(arg) ) {
                options.save = false;
                continue;
            }
            if ( "-parallel".equals(arg) || "--parallel".equals(arg) ) {
                options.parallel = true;
                continue;
            }
            if ( "--stats".equals(arg) ) {
                options.statistics = true;
                continue;
            }
            if ( "--help".equals(arg) || "-h".equals(arg) ) {
                options.showHelp = true;
                continue;
            }
            if ( "--scene".equals(arg) || "-s".equals(arg) ) {
                if ( i + 1 >= args.length ) {
                    System.err.println("Missing value for " + arg);
                    options.showHelp = true;
                    return options;
                }
                options.sceneFile = args[++i];
                continue;
            }
            if ( "--mesh-acceleration".equals(arg) || "-m".equals(arg) ) {
                if ( i + 1 >= args.length ) {
                    System.err.println("Missing value for " + arg);
                    options.showHelp = true;
                    return options;
                }
                String value = args[++i];
                TriangleMeshAccelerationMethod[] method = {options.meshAccelerationMethod};
                if ( !TriangleMeshAccelerationMethodUtil.fromName(value, method) ) {
                    System.err.println("Unknown mesh acceleration method: " + value);
                    options.showHelp = true;
                    return options;
                }
                options.meshAccelerationMethod = method[0];
                continue;
            }
            if ( "--output".equals(arg) || "-o".equals(arg) ) {
                if ( i + 1 >= args.length ) {
                    System.err.println("Missing value for " + arg);
                    options.showHelp = true;
                    return options;
                }
                options.outputFile = args[++i];
                continue;
            }
            if ( arg.startsWith("-") ) {
                System.err.println("Unknown option: " + arg);
                options.showHelp = true;
                return options;
            }

            if ( positionalCount == 0 ) {
                options.sceneFile = arg;
            }
            else if ( positionalCount == 1 ) {
                options.outputFile = arg;
            }
            else {
                System.err.println("Unexpected argument: " + arg);
                options.showHelp = true;
                return options;
            }
            positionalCount++;
        }

        return options;
    }

    static void printUsage()
    {
        System.out.println("Usage: RaytracerSimple [options] [scene_file]");
        System.out.println("Options:");
        System.out.println("  --scene, -s <file>     MIT scene file (.ray)");
        System.out.println("  --output, -o <file>    Output image file (.png/.ppm/.jpg); a .png name is written");
        System.out.println("                         as .ppm when PNG export is not available");
        System.out.println("  --nosave, -n           Render only, no image file");
        System.out.println("  -parallel, --parallel  Render tiles in parallel");
        System.out.println("  --mesh-acceleration, -m <method>");
        System.out.println("                         Triangle mesh ray acceleration:");
        System.out.println("                         bruteforce (none), wald2007 (binned SAH");
        System.out.println("                         BVH, default) or voxel (uniform grid,");
        System.out.println("                         RenderPark's voxel grid)");
        System.out.println("  --stats                Count rays and acceleration structure work");
        System.out.println("                         (RaytraceStatistics) and print a summary");
        System.out.println("  --help, -h             Show this help");
        System.out.println();
        System.out.println("Legacy compatibility:");
        System.out.println("  - `nosave` (without dashes) is still accepted.");
    }

    String getSceneFile()
    {
        return sceneFile;
    }

    String getOutputFile()
    {
        return outputFile;
    }

    boolean shouldSave()
    {
        return save;
    }

    boolean shouldUseParallelExecutor()
    {
        return parallel;
    }

    boolean shouldPrintStatistics()
    {
        return statistics;
    }

    boolean shouldShowHelp()
    {
        return showHelp;
    }

    TriangleMeshAccelerationMethod getMeshAccelerationMethod()
    {
        return meshAccelerationMethod;
    }
}
