#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "model/MeshModel.h"
#include "options/MeshExampleOptions.h"

MeshExampleOptions::MeshExampleOptions():
    CommandLineOptionGroup("mesh", "Mesh viewer options"),
    tangibleServer("tangible-server", "URL", "Websocket URL of the tangible interface server (see "
        "cpp/testsuite/Tools/TangibleInterfaceMarkersDetectorServer); by default ws://localhost:8090/v1/values.",
        nullptr),
    sceneFile()
{
    addOption(tangibleServer);
}

void
MeshExampleOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Shows the mesh or scene FILE (any format of EnvironmentPersistence: obj, 3ds, ply...) in a window, and moves it with the poses of a tangible interface server.");
    parser.setOperandCount(1, 1);
    parser.addGroup(*this);
}

void
MeshExampleOptions::takeOperands(const CommandLineParseResult &result) {
    if ( result.getOperandCount() > 0 ) {
        sceneFile = result.getOperand(0);
    }
}

const java::String &
MeshExampleOptions::getSceneFile() const {
    return sceneFile;
}

void
MeshExampleOptions::applyTo(MeshModel &model) const {
    if ( tangibleServer.isGiven() ) {
        model.setTangibleServiceUrl(tangibleServer.getValue());
    }
}
