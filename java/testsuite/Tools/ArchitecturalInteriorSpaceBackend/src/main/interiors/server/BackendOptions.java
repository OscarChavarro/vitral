package interiors.server;

import java.nio.file.Path;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.FileOption;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;

final class BackendOptions extends CommandLineOptionGroup
{
    private static final int DEFAULT_PORT = 4203;
    private static final int LARGEST_PORT = 65535;

    private static final int DEFAULT_TIMEOUT_SECONDS = 600;
    private static final int LARGEST_TIMEOUT_SECONDS = 86400;

    private final FileOption environments;
    private final FileOption sounds;
    private final IntegerOption port;
    private final FileOption renderparkHome;
    private final IntegerOption jobTimeoutSeconds;

    BackendOptions()
    {
        super("server", "Server options");
        environments = new FileOption("environments",
            "Folder of the environments, with one folder for each one. It is made when it does not exist.",
            Path.of(System.getProperty("user.home"), "VITRAL", "auralizationEnvironments").toString());
        sounds = new FileOption("sounds",
            "Folder of the sounds of the sources, the same one that DistributedAudioSetup explores.",
            "/samples/music/mp3/SoundEffects");
        sounds.setShortName('s');
        port = new IntegerOption("port", "PORT", "Port of the server, which only answers to this computer.",
            DEFAULT_PORT);
        port.setShortName('p');
        port.setRange(1, LARGEST_PORT);
        renderparkHome = new FileOption("renderpark-home",
            "Folder of rpkCpp, already built, whose program rpk computes the light.",
            "/paradigmas/master/algoritmos_basicos_3d/renderpark/rpkCpp");
        jobTimeoutSeconds = new IntegerOption("job-timeout-seconds", "SECONDS",
            "Longest time of a calculation of light. A longer one is stopped.", DEFAULT_TIMEOUT_SECONDS);
        jobTimeoutSeconds.setRange(1, LARGEST_TIMEOUT_SECONDS);
        addOption(environments);
        addOption(sounds);
        addOption(port);
        addOption(renderparkHome);
        addOption(jobTimeoutSeconds);
    }

    Path getEnvironments()
    {
        return Path.of(environments.getValue());
    }

    Path getSounds()
    {
        return Path.of(sounds.getValue());
    }

    Path getRenderparkHome()
    {
        return Path.of(renderparkHome.getValue());
    }

    int getJobTimeoutSeconds()
    {
        return jobTimeoutSeconds.getValue();
    }

    int getPort()
    {
        return port.getValue();
    }
}
