/* global process, console */
import { spawn } from "node:child_process";
import { statSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { CommandLineOptionGroup } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup";
import { CommandLineParser } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/CommandLineParser";
import { FileOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/FileOption";
import { IntegerOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/IntegerOption";
import { StringOption } from "@vitral/base/vsdk/toolkit/common/commandLineOptions/StringOption";
import { SoundFolderServer } from "../server/SoundFolderServer.mjs";

const sounds = new FileOption(
    "sounds",
    "Folder whose sounds are explored, the root of the tree.",
    "/samples/music/mp3/SoundEffects",
);
const address = new StringOption(
    "address",
    "ADDRESS",
    "Address of this computer that serves the page: 0.0.0.0 for the whole network, which can then read the sounds.",
    "127.0.0.1",
);
const port = new IntegerOption("port", "PORT", "Port that serves the page.", 4202);
port.setShortName("p");
port.setRange(1, 65535);
sounds.setShortName("s");
const interiorsPort = new IntegerOption(
    "interiors-port",
    "PORT",
    "Port of ArchitecturalInteriorSpaceBackend in this computer, which keeps the buildings of the virtual world.",
    4203,
);
interiorsPort.setRange(1, 65535);
const options = new CommandLineOptionGroup("server", "Server options");
options.addOption(sounds);
options.addOption(address);
options.addOption(port);
options.addOption(interiorsPort);

const parser = new CommandLineParser("DistributedAudioSetup", "[options]");
parser.setDescription("Serves the tool that builds a physical environment of auralization, to be opened in a browser.");
parser.addGroup(options);
const exitCode = CommandLineParser.reportOutcome(parser, parser.parse(process.argv.slice(2)));
if (exitCode !== null) {
    process.exit(exitCode);
}
if (!statSync(sounds.getValue(), { throwIfNoEntry: false })?.isDirectory()) {
    console.error("There is no folder " + sounds.getValue() + ": give the one of your sounds with --sounds");
    process.exit(CommandLineParser.EXIT_CODE_USAGE_ERROR);
}

const server = new SoundFolderServer(sounds.getValue());
const soundPort = await server.start(0);
console.log("Sounds of " + sounds.getValue());

const project = join(dirname(fileURLToPath(import.meta.url)), "..");
const angular = spawn(
    process.execPath,
    [
        join(project, "node_modules/@angular/cli/bin/ng.js"),
        "serve",
        "--host",
        address.getValue(),
        "--port",
        String(port.getValue()),
    ],
    {
        cwd: project,
        stdio: "inherit",
        env: {
            ...process.env,
            SOUND_FOLDER_PORT: String(soundPort),
            INTERIORS_PORT: String(interiorsPort.getValue()),
        },
    },
);
for (const signal of ["SIGINT", "SIGTERM"]) {
    process.on(signal, () => angular.kill(signal));
}
angular.on("exit", (code) => {
    server.stop();
    process.exitCode = code ?? 0;
});
