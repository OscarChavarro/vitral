#include <cstdio>

#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadCommandInterpreter.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadCaptureImage.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadPersistence.h"
#include "vsdk/toolkit/io/json/JsonWriter.h"

#include "common/SketchpadApplication.h"
#include "common/SketchpadApplicationOptions.h"
#include "headless/HeadlessOptions.h"
#include "headless/StdioServerTask.h"

using jackson::databind::JsonNode;

static const long LOOP_MILLISECONDS = 20;

/**
Sketchpad without a window: for tests, for work in batch, and for the agents.
*/
class HeadlessMain {
  private:
    static bool runCommands(SketchpadApplication &application, const java::String &fileName);
    static bool writeResults(SketchpadApplication &application, const HeadlessOptions &options);

  public:
    static int run(int argc, char **argv);
};

/** Stops at the first command that fails */
bool
HeadlessMain::runCommands(SketchpadApplication &application, const java::String &fileName)
{
    JsonNode tree;
    const SketchpadResult read = SketchpadPersistence::readTree(fileName, tree);
    const JsonNode commands = tree.path("commands");
    if ( !read.isOk() || !commands.isArray() ) {
        fprintf(stderr, "%s: %s\n", fileName.c_str(), read.isOk() ? "it needs a list \"commands\"" :
            read.getMessage().c_str());
        return false;
    }
    SketchpadCommandInterpreter interpreter(nullptr, &application.getWorkspace());
    for ( long i = 0; i < commands.size(); i++ ) {
        const JsonNode &command = commands.path(i);
        const JsonNode &given = command.path("arguments");
        JsonNode data;
        const SketchpadResult result = interpreter.execute(command.path("command").asText(),
            given.isObject() ? given : JsonNode::newObject(), data);
        if ( !result.isOk() ) {
            fprintf(stderr, "Command %ld, %s: %s\n", i + 1, command.path("command").asText().c_str(),
                result.getMessage().c_str());
            return false;
        }
        printf("%s\n", JsonWriter::toString(data).c_str());
    }
    return true;
}

bool
HeadlessMain::writeResults(SketchpadApplication &application, const HeadlessOptions &options)
{
    const SketchpadDisplayFile &file = application.getWorkspace().getVisibleSession().getDisplayFile();
    if ( options.hasCapture() ) {
        bool written = false;
        try {
            java::FileOutputStream stream(options.getCaptureFile().c_str());
            written = SketchpadCaptureImage::writePng(file, options.getCaptureSize(), stream);
        }
        catch ( const java::IOException & ) {
            // Reported below
        }
        if ( !written ) {
            fprintf(stderr, "Cannot write %s\n", options.getCaptureFile().c_str());
            return false;
        }
    }
    if ( options.hasPlot() ) {
        const SketchpadResult result =
            SketchpadPersistence::writeFile(options.getPlotFile(), SketchpadPersistence::toSvg(file));
        if ( !result.isOk() ) {
            fprintf(stderr, "%s\n", result.getMessage().c_str());
            return false;
        }
    }
    return true;
}

int
HeadlessMain::run(int argc, char **argv)
{
    SketchpadApplicationOptions options;
    HeadlessOptions headlessOptions;
    CommandLineParser parser("SketchpadHeadless", "[options]");
    parser.setDescription("Sketchpad without a window, for scripts and AI agents.");
    parser.enablePrintConfiguration();
    parser.addGroup(options);
    parser.addGroup(headlessOptions);
    const CommandLineParseResult parsed = parser.parse(argc, argv);
    int exitCode = 0;
    if ( CommandLineParser::reportOutcome(parser, parsed, &exitCode) ) {
        return exitCode;
    }

    SketchpadApplication application(options);
    if ( !application.start(options) ||
        (headlessOptions.hasCommands() && !runCommands(application, headlessOptions.getCommandFile())) ) {
        return 1;
    }
    if ( headlessOptions.isServingStdio() ) {
        StdioServerTask task(application.getDispatcher());
        java::Thread thread(&task);
        thread.start();
        while ( !task.isFinished() ) {
            application.getQueue().waitForPending(LOOP_MILLISECONDS);
            application.update();
        }
        thread.join();
    }
    else if ( options.isServing() ) {
        // Until a signal ends the program
        for ( ;; ) {
            application.getQueue().waitForPending(LOOP_MILLISECONDS);
            application.update();
        }
    }
    return writeResults(application, headlessOptions) ? 0 : 1;
}

int
main(int argc, char **argv)
{
    return HeadlessMain::run(argc, argv);
}
