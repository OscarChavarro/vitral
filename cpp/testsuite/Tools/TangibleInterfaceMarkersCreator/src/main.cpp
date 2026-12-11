#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "TangibleInterfaceMarkersCreator.h"

int
main(int argc, char** argv) {
    TangibleInterfaceMarkersCreatorOptions options;
    CommandLineParser parser("tangibleInterfaceMarkersCreator", "[options]");
    options.configure(parser);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if (CommandLineParser::reportOutcome(parser, result, &exitCode)) {
        return exitCode;
    }

    TangibleInterfaceMarkersCreator application(options);

    if (!application.init()) {
        return 1;
    }

    application.process();
    application.exportPdf();

    return 0;
}
