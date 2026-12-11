#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "TangibleInterfaceLabelsCreator.h"

int
main(int argc, char** argv) {
    TangibleInterfaceLabelsCreatorOptions options;
    CommandLineParser parser("tangibleInterfaceLabelsCreator", "[options]");
    options.configure(parser);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if (CommandLineParser::reportOutcome(parser, result, &exitCode)) {
        return exitCode;
    }

    TangibleInterfaceLabelsCreator application(options);

    if (!application.init()) {
        return 1;
    }

    application.process();
    application.exportPdf();

    return 0;
}
