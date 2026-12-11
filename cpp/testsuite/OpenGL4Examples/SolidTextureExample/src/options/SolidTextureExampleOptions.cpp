#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "model/SolidTextureModel.h"
#include "options/SolidTextureExampleOptions.h"

SolidTextureExampleOptions::SolidTextureExampleOptions():
    CommandLineOptionGroup("solid-texture", "Solid texture viewer options"),
    tangibleServer("tangible-server", "URL", "Websocket URL of the tangible interface server (see "
        "cpp/testsuite/Tools/TangibleInterfaceMarkersDetectorServer); by default ws://localhost:8090/v1/values.",
        nullptr),
    sceneFile()
{
    addOption(tangibleServer);
}

void
SolidTextureExampleOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Shows the solid textures of the mesh or scene FILE (any format of EnvironmentPersistence: obj, 3ds, ply...) in a window, and moves it with the poses of a tangible interface server.");
    parser.setOperandCount(1, 1);
    parser.addGroup(*this);
}

void
SolidTextureExampleOptions::takeOperands(const CommandLineParseResult &result) {
    if ( result.getOperandCount() > 0 ) {
        sceneFile = result.getOperand(0);
    }
}

const java::String &
SolidTextureExampleOptions::getSceneFile() const {
    return sceneFile;
}

void
SolidTextureExampleOptions::applyTo(SolidTextureModel &model) const {
    if ( tangibleServer.isGiven() ) {
        model.setTangibleServiceUrl(tangibleServer.getValue());
    }
}
