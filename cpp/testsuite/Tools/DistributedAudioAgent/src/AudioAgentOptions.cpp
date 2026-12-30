#include "AudioAgentOptions.h"

#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"

const int AudioAgentOptions::DEFAULT_PORT;

AudioAgentOptions::AudioAgentOptions()
    : CommandLineOptionGroup("audioAgent", "Agent options"),
      address("address", "ADDRESS",
              "Address of this computer that listens: 0.0.0.0 for the clients of the network, which needs --key-file.",
              "127.0.0.1"),
      port("port", "PORT", "Port that listens, or 0 for a free one.", DEFAULT_PORT),
      keyFile("key-file", "File whose first line is the key that the clients give in the address (?key=...).", ""),
      allowedOrigin("allowed-origin", "ORIGIN",
                    "Origin of the web page that can connect, as http://localhost:4200. Without it, no page can.", ""),
      soundFolder("sounds", "Folder of the sounds that the clients can load. Without it, they can load none.", "")
{
    port.setRange(0, 65535);
    port.setShortName('p');
    soundFolder.setShortName('s');
    addOption(address);
    addOption(port);
    addOption(keyFile);
    addOption(allowedOrigin);
    addOption(soundFolder);
}

void AudioAgentOptions::configure(CommandLineParser &parser)
{
    parser.setDescription("Controls the loudspeakers and the microphones of this computer with the messages of its "
                          "clients, through a WebSocket.");
    parser.setOperandCount(0, 0);
    parser.addGroup(*this);
}

const java::String &AudioAgentOptions::getAddress() const
{
    return address.getValue();
}

int AudioAgentOptions::getPort() const
{
    return port.getValue();
}

const java::String &AudioAgentOptions::getKeyFile() const
{
    return keyFile.getValue();
}

const java::String &AudioAgentOptions::getAllowedOrigin() const
{
    return allowedOrigin.getValue();
}

const java::String &AudioAgentOptions::getSoundFolder() const
{
    return soundFolder.getValue();
}
