#include <cstdio>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"

#include "common/SketchpadApplication.h"
#include "common/SketchpadApplicationOptions.h"
#include "tek4014/Tek4014Options.h"
#include "tek4014/Tek4014Session.h"
#include "tek4014/Terminal.h"

static const int BUSY_MILLISECONDS = 40;
static const int IDLE_MILLISECONDS = 1000;

/**
Sketchpad on a Tektronix 4014, or on the Tek window of `xterm`.
*/
class Tek4014Main {
  public:
    static int run(int argc, char **argv);
};

int
Tek4014Main::run(int argc, char **argv)
{
    SketchpadApplicationOptions options;
    Tek4014Options tekOptions;
    CommandLineParser parser("SketchpadTek4014", "[options]");
    parser.setDescription("Sketchpad on a Tektronix 4014 terminal. Run it in the Tek window of xterm: "
        "xterm -t -e SketchpadTek4014");
    parser.enablePrintConfiguration();
    parser.addGroup(options);
    parser.addGroup(tekOptions);
    const CommandLineParseResult parsed = parser.parse(argc, argv);
    int exitCode = 0;
    if ( CommandLineParser::reportOutcome(parser, parsed, &exitCode) ) {
        return exitCode;
    }

    // The terminal is destroyed after the application, that may wake it up
    Terminal terminal;
    SketchpadApplication application(options);
    application.getQueue().setWakeUp(&terminal);
    if ( !application.start(options) ) {
        return 1;
    }
    if ( !terminal.open() ) {
        fprintf(stderr, "A terminal is needed: use xterm -t -e, or runTek4014.sh\n");
        return 1;
    }
    terminal.setBitsPerSecond(tekOptions.getBitsPerSecond());

    SketchpadShell &shell = application.getShell();
    Tek4014Session session(shell, &terminal, tekOptions.isHighResolution());
    session.begin();
    java::ArrayList<int> bytes;
    bool connected = true;
    while ( connected && !shell.isQuitting() && !Terminal::isInterrupted() ) {
        connected = terminal.waitForInput(shell.isBusy() ? BUSY_MILLISECONDS : IDLE_MILLISECONDS, bytes);
        for ( long i = 0; i < bytes.size(); i++ ) {
            session.receive(bytes.get(i));
        }
        application.update();
        session.refresh();
    }
    session.end();
    terminal.close();
    return 0;
}

int
main(int argc, char **argv)
{
    return Tek4014Main::run(argc, argv);
}
