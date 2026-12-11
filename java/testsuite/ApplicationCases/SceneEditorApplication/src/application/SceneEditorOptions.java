package application;

import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.FlagOption;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;
import vsdk.toolkit.common.commandLineOptions.StringOption;

/**
The options of the Scene Editor shared by all its variants (C++ Xt, GTK 4,
X11 framebuffer, the minimal kernel, and this AWT/JOGL one), so that each
feature has the same option in every variant that offers it. A variant
registers only the features it has (`Feature` flags); its own options
(window system options) are other groups of its `main`.

The environment variables `SCENE_EDITOR_GUI_LANGUAGE` and
`SCENE_EDITOR_GUI_LOCALE` only give the defaults of `--gui-language` and
`--gui-locale`.
*/
public class SceneEditorOptions extends CommandLineOptionGroup
{
    /**
    The features that a variant may offer, besides `--gui-language`, which
    every variant has. The values are bit flags, as in C++.
    */
    public enum Feature {
        /// `--gui-locale`: the C library locale of the GUI texts (Xt, GTK)
        GUI_LOCALE(1),
        /// `--tangible-server`: variants with network
        TANGIBLE_SERVER(2),
        /// `--automation-service` and `--automation-port`: variants with
        /// the MCP automation service
        AUTOMATION_SERVICE(4);

        private final int flag;

        Feature(int flag)
        {
            this.flag = flag;
        }

        public int getFlag()
        {
            return flag;
        }
    }

    private static final String PROGRAM_NAME = "SceneEditorApplication";
    private static final String DEFAULT_GUI_LANGUAGE = "english";
    private static final String GUI_LANGUAGE_VARIABLE = "SCENE_EDITOR_GUI_LANGUAGE";
    private static final String GUI_LOCALE_VARIABLE = "SCENE_EDITOR_GUI_LOCALE";
    private static final String DEFAULT_TANGIBLE_SERVER_URL = "ws://127.0.0.1:8090/v1/values";
    private static final int DEFAULT_AUTOMATION_PORT = 1234;
    private static final int MAXIMUM_PORT = 65535;

    private final int features;
    private final StringOption guiLanguage;
    private final StringOption guiLocale;
    private final StringOption tangibleServer;
    private final FlagOption automationService;
    private final IntegerOption automationPort;

    /**
    @param features the `Feature` flags of the variant
    */
    public SceneEditorOptions(int features)
    {
        super("scene-editor", "Scene Editor options");
        this.features = features;
        guiLanguage = new StringOption("gui-language", "NAME", "GUI definition of etc/gui to use (english, "
            + "spanish...); the SCENE_EDITOR_GUI_LANGUAGE environment variable gives the default.",
            environmentValue(GUI_LANGUAGE_VARIABLE, DEFAULT_GUI_LANGUAGE));
        guiLocale = new StringOption("gui-locale", "NAME", "C library locale of the GUI texts (by default "
            + "C.UTF-8, or the locale of the environment); the SCENE_EDITOR_GUI_LOCALE environment variable "
            + "gives the default.", environmentValue(GUI_LOCALE_VARIABLE, null));
        tangibleServer = new StringOption("tangible-server", "URL", "Websocket URL of the tangible interface "
            + "service that the Tools > Tangible interface client dialog proposes.", DEFAULT_TANGIBLE_SERVER_URL);
        automationService = new FlagOption("automation-service",
            "Start the MCP automation service (JSON-RPC over TCP).", false, false);
        automationPort = new IntegerOption("automation-port", "N", "TCP port of the MCP automation service.",
            DEFAULT_AUTOMATION_PORT);
        automationPort.setRange(1, MAXIMUM_PORT);
        addOption(guiLanguage);
        if ( hasFeature(Feature.GUI_LOCALE) ) {
            addOption(guiLocale);
        }
        if ( hasFeature(Feature.TANGIBLE_SERVER) ) {
            addOption(tangibleServer);
        }
        if ( hasFeature(Feature.AUTOMATION_SERVICE) ) {
            addOption(automationService);
            addOption(automationPort);
        }
    }

    private static String environmentValue(String variable, String fallback)
    {
        String value = System.getenv(variable);
        return value != null && !value.isEmpty() ? value : fallback;
    }

    /**
    Declares the command line of the editor on `parser`: this group and
    the description. The variant adds its own groups.
    */
    public void configure(CommandLineParser parser)
    {
        parser.setDescription("The VITRAL Scene Editor: creates, imports and edits scenes of solids, lights and "
            + "cameras, and renders them in its viewports.");
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    /**
    The name the parser and the messages of every variant use
    */
    public static String getProgramName()
    {
        return PROGRAM_NAME;
    }

    /**
    Reports, on the standard error, an argument that no option of the
    editor nor of its window system toolkit takes, as the parser does
    */
    public static void reportUnknownOption(String argument)
    {
        System.err.print(PROGRAM_NAME + ": error: unknown option '" + argument + "'\nTry '" + PROGRAM_NAME
            + " --help'.\n");
    }

    public boolean hasFeature(Feature feature)
    {
        return (features & feature.getFlag()) != 0;
    }

    /**
    The GUI definition of etc/gui to use (`english`, `spanish`...)
    */
    public String getGuiLanguage()
    {
        return guiLanguage.getValue();
    }

    /**
    @return true when `--gui-locale` (or its environment variable) names a
    locale
    */
    public boolean isGuiLocaleGiven()
    {
        return hasFeature(Feature.GUI_LOCALE) && guiLocale.hasValue();
    }

    public String getGuiLocale()
    {
        return guiLocale.getValue();
    }

    /**
    The websocket URL of the tangible interface service the editor
    proposes (`ws://127.0.0.1:8090/v1/values` by default)
    */
    public String getTangibleServerUrl()
    {
        return tangibleServer.getValue();
    }

    public boolean isAutomationServiceRequested()
    {
        return hasFeature(Feature.AUTOMATION_SERVICE) && automationService.getValue();
    }

    public int getAutomationPort()
    {
        return automationPort.getValue();
    }
}
