package interiors.server;

import interiors.radiosity.RenderparkProgram;
import interiors.store.EnvironmentStore;
import interiors.store.SoundFolder;
import interiors.store.StoreException;
import java.io.IOException;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;

public final class ArchitecturalInteriorSpaceBackend
{
    private ArchitecturalInteriorSpaceBackend()
    {
    }

    public static void main(String[] args)
    {
        BackendOptions options = new BackendOptions();
        CommandLineParser parser = new CommandLineParser("ArchitecturalInteriorSpaceBackend", "[options]");
        parser.setDescription("Keeps the interiors of buildings that are edited from the page of " +
            "DistributedAudioSetup, or from other programs.");
        parser.enablePrintConfiguration();
        parser.addGroup(options);
        int[] exitCode = {0};
        if ( CommandLineParser.reportOutcome(parser, parser.parse(args), exitCode) ) {
            System.exit(exitCode[0]);
        }

        try {
            BackendServer server = new BackendServer(new EnvironmentStore(options.getEnvironments()),
                new SoundFolder(options.getSounds()), options.getPort(),
                new RenderparkProgram(options.getRenderparkHome()),
                options.getJobTimeoutSeconds());
            Runtime.getRuntime().addShutdownHook(new Thread(server::close));
            server.start();
            System.out.println("Environments of " + options.getEnvironments() +
                " in http://127.0.0.1:" + server.getPort());
            System.out.println("Sounds of " + options.getSounds());
        }
        catch ( IOException | StoreException e ) {
            System.err.println("The server cannot start: " + e.getMessage());
            System.exit(1);
        }
    }
}
