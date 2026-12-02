#include <cstdio>

#include "java/util/ArrayList.txx"
#include "CommandOptionsProcessor.h"
const char* CommandOptionsProcessor::DEFAULT_SCENE_FILE = "../../../../etc/geometry/mitscenes/balls.ray";
const char* CommandOptionsProcessor::DEFAULT_OUTPUT_FILE_NAME = "./output.png";

CommandOptionsProcessor::CommandOptionsProcessor()
    : sceneFile(DEFAULT_SCENE_FILE), outputFile(DEFAULT_OUTPUT_FILE_NAME),
      save(true), parallel(false), statistics(false), showHelp(false),
      meshAccelerationMethod(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH)
{
}

CommandOptionsProcessor CommandOptionsProcessor::process(const java::ArrayList<java::String>& args)
{
    CommandOptionsProcessor options;
    int positionalCount = 0;

    for (long int i = 0; i < args.size(); i++) {
        java::String arg = args.get(i);
        if ( arg.equals("nosave") || arg.equals("--nosave") || arg.equals("-n") ) {
            options.save = false;
            continue;
        }
        if ( arg.equals("-parallel") || arg.equals("--parallel") ) {
            options.parallel = true;
            continue;
        }
        if ( arg.equals("--stats") ) {
            options.statistics = true;
            continue;
        }
        if ( arg.equals("--help") || arg.equals("-h") ) {
            options.showHelp = true;
            continue;
        }
        if ( arg.equals("--scene") || arg.equals("-s") ) {
            if ( i + 1 >= args.size() ) {
                fprintf(stderr, "Missing value for %s\n", arg.c_str());
                options.showHelp = true;
                return options;
            }
            options.sceneFile = args.get(++i);
            continue;
        }
        if ( arg.equals("--mesh-acceleration") || arg.equals("-m") ) {
            if ( i + 1 >= args.size() ) {
                fprintf(stderr, "Missing value for %s\n", arg.c_str());
                options.showHelp = true;
                return options;
            }
            java::String value = args.get(++i);
            if ( !TriangleMeshAccelerationMethodUtil::fromName(value.c_str(),
                     options.meshAccelerationMethod) ) {
                fprintf(stderr, "Unknown mesh acceleration method: %s\n", value.c_str());
                options.showHelp = true;
                return options;
            }
            continue;
        }
        if ( arg.equals("--output") || arg.equals("-o") ) {
            if ( i + 1 >= args.size() ) {
                fprintf(stderr, "Missing value for %s\n", arg.c_str());
                options.showHelp = true;
                return options;
            }
            options.outputFile = args.get(++i);
            continue;
        }
        if ( !arg.isEmpty() && arg.charAt(0) == '-' ) {
            fprintf(stderr, "Unknown option: %s\n", arg.c_str());
            options.showHelp = true;
            return options;
        }

        if ( positionalCount == 0 ) options.sceneFile = arg;
        else if ( positionalCount == 1 ) options.outputFile = arg;
        else {
            fprintf(stderr, "Unexpected argument: %s\n", arg.c_str());
            options.showHelp = true;
            return options;
        }
        positionalCount++;
    }

    return options;
}

void CommandOptionsProcessor::printUsage()
{
    printf("Usage: RaytracerSimple [options] [scene_file]\n");
    printf("Options:\n");
    printf("  --scene, -s <file>     MIT scene file (.ray)\n");
    printf("  --output, -o <file>    Output image file (.png/.ppm/.jpg); a .png name is written\n");
    printf("                         as .ppm when PNG export is not available\n");
    printf("  --nosave, -n           Render only, no image file\n");
    printf("  -parallel, --parallel  Render tiles in parallel\n");
    printf("  --mesh-acceleration, -m <method>\n");
    printf("                         Triangle mesh ray acceleration:\n");
    printf("                         bruteforce (none), wald2007 (binned SAH\n");
    printf("                         BVH, default) or voxel (uniform grid,\n");
    printf("                         RenderPark's voxel grid)\n");
    printf("  --stats                Count rays and acceleration structure work\n");
    printf("                         (RaytraceStatistics) and print a summary\n");
    printf("  --help, -h             Show this help\n\n");
    printf("Legacy compatibility:\n");
    printf("  - `nosave` (without dashes) is still accepted.\n");
}

const java::String& CommandOptionsProcessor::getSceneFile() const { return sceneFile; }
const java::String& CommandOptionsProcessor::getOutputFile() const { return outputFile; }
bool CommandOptionsProcessor::shouldSave() const { return save; }
bool CommandOptionsProcessor::shouldUseParallelExecutor() const { return parallel; }
bool CommandOptionsProcessor::shouldPrintStatistics() const { return statistics; }
bool CommandOptionsProcessor::shouldShowHelp() const { return showHelp; }
TriangleMeshAccelerationMethod CommandOptionsProcessor::getMeshAccelerationMethod() const { return meshAccelerationMethod; }
