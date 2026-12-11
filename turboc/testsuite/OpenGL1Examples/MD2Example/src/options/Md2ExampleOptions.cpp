#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "options/Md2ExampleOptions.h"

const char *const Md2ExampleOptions::DEFAULT_MODEL_FILE = "../../../../etc/md2/samourai.md2";

Md2ExampleOptions::Md2ExampleOptions():
    CommandLineOptionGroup("md2", "MD2 viewer options"),
    events("events", "Read the model through a MonitoredPersistenceElement and write its events as NDJSON to FILE "
        "(doc/persistenceEventFormat.md).", NULL),
    commands("commands", "Poll FILE for GuiViewerCommand lines.", NULL),
    select("select", "NAME TYPE", "Apply one selectElement command at start (element name and type, as "
        "md2.triangles.triangle[66] int[][])."),
    modelFile(DEFAULT_MODEL_FILE)
{
    addOption(events);
    addOption(commands);
    addOption(select);
}

void
Md2ExampleOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Shows the Quake II MD2 model MODEL.md2 (by default etc/md2/samourai.md2) and connects "
        "it to external tools. Escape ends it.");
    parser.setOperandCount(0, 1);
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

void
Md2ExampleOptions::takeOperands(const CommandLineParseResult &result) {
    if ( result.getOperandCount() > 0 ) {
        modelFile = result.getOperand(0);
    }
}

const String &
Md2ExampleOptions::getModelFile() const {
    return modelFile;
}

const String &
Md2ExampleOptions::getEventsFile() const {
    return events.getValue();
}

const String &
Md2ExampleOptions::getCommandsFile() const {
    return commands.getValue();
}

BOOLEAN
Md2ExampleOptions::shouldSelect() const {
    return select.isGiven();
}

const String &
Md2ExampleOptions::getSelectElementName() const {
    return select.getFirst();
}

const String &
Md2ExampleOptions::getSelectType() const {
    return select.getSecond();
}
