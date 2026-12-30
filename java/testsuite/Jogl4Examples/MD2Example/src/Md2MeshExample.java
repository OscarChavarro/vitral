// AWT GUI java classes
import java.awt.BorderLayout;
import java.awt.Dimension;
import java.awt.event.KeyAdapter;
import java.awt.event.KeyEvent;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.net.Socket;
import java.util.ArrayList;
import java.util.List;

// Swing GUI java classes
import javax.swing.JFrame;
import javax.swing.SwingUtilities;
import javax.swing.Timer;

// JOGL classes
import com.jogamp.opengl.GLCapabilities;
import com.jogamp.opengl.GLProfile;
import com.jogamp.opengl.awt.GLCanvas;

// VSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.WindowSystemOptions;
import vsdk.toolkit.gui.controllers.GuiViewerCommand;
import vsdk.toolkit.gui.controllers.GuiViewerCommandFilePoller;
import vsdk.toolkit.gui.controllers.GuiViewerCommandQueue;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.MonitoredPersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceEvent;
import vsdk.toolkit.io.QueuePersistenceEventSink;
import vsdk.toolkit.io.SocketGuiViewerCommandReceiver;
import vsdk.toolkit.io.SocketPersistenceEventReporter;

// Application
import options.Md2ExampleOptions;
import viewer.Md2AssetViewer;

/**
A window that shows a Quake II MD2 model with `Md2AssetViewer`, and connects
it to external tools (`doc/agents/modularVisualizerPluginsPlan.md`):

<pre>
MD2Example [options] [MODEL.md2]
</pre>

`Md2ExampleOptions` has the options (`--events FILE`, `--commands FILE`,
`--connect HOST:PORT`, `--select NAME TYPE`); `--help` lists them. Without a
model, it shows `etc/md2/samourai.md2`. Escape ends it.
*/
public class Md2MeshExample extends JFrame {
    private static final int WINDOW_WIDTH = 640;
    private static final int WINDOW_HEIGHT = 480;
    private static final int COMMAND_POLL_MILLISECONDS = 100;

    private final Md2AssetViewer viewer;
    private final GLCanvas canvas;
    private final List<AutoCloseable> transports;

    public Md2MeshExample(Md2AssetViewer viewer) {
        super("VITRAL Quake MD2 mesh test - JOGL");
        this.viewer = viewer;
        this.transports = new ArrayList<>();

        GLCapabilities glCaps = new GLCapabilities(GLProfile.get(GLProfile.GL4));
        glCaps.setDepthBits(64);

        canvas = new GLCanvas(glCaps);
        viewer.attachTo(canvas);
        canvas.addKeyListener(new KeyAdapter() {
            @Override
            public void keyPressed(KeyEvent e) {
                if ( AwtSystem.awt2vsdkEvent(e).getKeycode() == vsdk.toolkit.gui.KeyEvent.KEY_ESC ) {
                    System.exit(0);
                }
            }
        });
        this.add(canvas, BorderLayout.CENTER);
        this.setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
    }

    @Override
    public Dimension getPreferredSize() {
        return new Dimension(WINDOW_WIDTH, WINDOW_HEIGHT);
    }

    /**
    Reads the model, through a monitor that reports its events when `--events`
    or `--connect` ask for them.
    */
    private void loadModel(Md2ExampleOptions options, Socket socket) throws IOException {
        File modelFile = new File(options.getModelFile());
        List<QueuePersistenceEventSink> sinks = new ArrayList<>();
        SocketPersistenceEventReporter fileReporter = null;

        if ( options.isEventsFileGiven() ) {
            QueuePersistenceEventSink sink = new QueuePersistenceEventSink();
            fileReporter = new SocketPersistenceEventReporter(sink,
                new FileOutputStream(options.getEventsFile()));
            fileReporter.start();
            sinks.add(sink);
        }
        if ( socket != null ) {
            QueuePersistenceEventSink sink = new QueuePersistenceEventSink();
            SocketPersistenceEventReporter socketReporter =
                new SocketPersistenceEventReporter(sink, socket);
            socketReporter.start();
            transports.add(socketReporter);
            sinks.add(sink);
        }

        try ( PersistenceElement file = new FilePersistenceElement(modelFile);
              PersistenceElement source = sinks.isEmpty() ? null :
                  new MonitoredPersistenceElement(file, (PersistenceEvent e) -> {
                      for ( QueuePersistenceEventSink sink : sinks ) {
                          sink.accept(e);
                      }
                  }) ) {
            viewer.load(source != null ? source : file, modelFile.getName(),
                modelFile.getAbsoluteFile().getParentFile());
        }
        finally {
            if ( fileReporter != null ) {
                fileReporter.close();
            }
        }
    }

    /** Connects the transports of the commands and reads the model. */
    private void start(Md2ExampleOptions options) throws IOException {
        GuiViewerCommandQueue queue = viewer.getCommandQueue();
        Socket socket = null;

        if ( options.shouldConnect() ) {
            socket = new Socket(options.getConnectHost(), options.getConnectPort());
            SocketGuiViewerCommandReceiver receiver =
                new SocketGuiViewerCommandReceiver(queue, socket);
            receiver.start();
            transports.add(receiver);
        }
        if ( options.shouldSelect() ) {
            queue.push(GuiViewerCommand.selectElement(options.getSelectElementName(),
                options.getSelectType()));
        }
        loadModel(options, socket);
        if ( options.isCommandsFileGiven() ) {
            GuiViewerCommandFilePoller poller =
                new GuiViewerCommandFilePoller(new File(options.getCommandsFile()));
            Timer timer = new Timer(COMMAND_POLL_MILLISECONDS, (e) -> {
                try {
                    if ( poller.poll(queue) > 0 ) {
                        canvas.repaint();
                    }
                }
                catch ( IOException ex ) {
                    Logger.reportMessageWithException(this, VSDK.WARNING,
                        "Md2MeshExample", "Cannot read the commands", ex);
                }
            });
            timer.start();
        }
        Runtime.getRuntime().addShutdownHook(new Thread(this::closeTransports));
    }

    private void closeTransports() {
        for ( AutoCloseable transport : transports ) {
            try {
                transport.close();
            }
            catch ( Exception e ) {
                System.err.println("Md2MeshExample: " + e.getMessage());
            }
        }
        transports.clear();
    }

    public static void main(String[] args) {
        Md2ExampleOptions options = new Md2ExampleOptions();
        WindowSystemOptions windowOptions = new WindowSystemOptions(WINDOW_WIDTH, WINDOW_HEIGHT,
            "VITRAL Quake MD2 mesh test - JOGL", false);
        CommandLineParser parser = new CommandLineParser("MD2Example", "[options] [MODEL.md2]");
        options.configure(parser);
        parser.addGroup(windowOptions);
        CommandLineParseResult result = parser.parse(args);
        int[] exitCode = {0};
        if ( CommandLineParser.reportOutcome(parser, result, exitCode) ) {
            System.exit(exitCode[0]);
        }
        options.takeOperands(result);

        SwingUtilities.invokeLater(() -> {
            Md2MeshExample f = new Md2MeshExample(new Md2AssetViewer());
            try {
                f.start(options);
            }
            catch ( IOException ex ) {
                Logger.reportMessageWithException(f, VSDK.ERROR, "Md2MeshExample",
                    "Input/Output error", ex);
                f.closeTransports();
                System.exit(1);
            }
            f.pack();
            AwtSystem.applyWindowSystemOptions(f, windowOptions);
            f.setVisible(true);
        });
    }
}
