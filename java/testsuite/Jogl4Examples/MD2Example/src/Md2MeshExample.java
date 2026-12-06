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
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.gui.AwtSystem;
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
import viewer.Md2AssetViewer;

/**
A window that shows a Quake II MD2 model with `Md2AssetViewer`, and connects
it to external tools (`doc/modularVisualizerPluginsPlan.md`):

<pre>
Md2MeshExample [model.md2] [--events file] [--commands file]
               [--connect host:port] [--select elementName type]
</pre>

- `--events file`: reads the model through a `MonitoredPersistenceElement`
  and writes its events as NDJSON to the file
  (`doc/persistenceEventFormat.md`).
- `--commands file`: polls the file for `GuiViewerCommand` lines.
- `--connect host:port`: connects to an external tool; the events go out
  and the commands come in on the same socket.
- `--select elementName type`: applies one command at start.

Without a model, it shows `etc/md2/samourai.md2`. Escape ends it.
*/
public class Md2MeshExample extends JFrame {
    private static final String ASSETS_PATH = "../../../../";
    private static final String DEFAULT_MODEL = ASSETS_PATH + "etc/md2/samourai.md2";
    private static final int COMMAND_POLL_MILLISECONDS = 100;

    /** The command line, parsed. */
    private static final class Options {
        private String modelPath = DEFAULT_MODEL;
        private String eventsPath;
        private String commandsPath;
        private String connectHost;
        private int connectPort;
        private String selectElementName;
        private String selectType;
    }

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
                if ( AwtSystem.awt2vsdkEvent(e).keycode == vsdk.toolkit.gui.KeyEvent.KEY_ESC ) {
                    System.exit(0);
                }
            }
        });
        this.add(canvas, BorderLayout.CENTER);
        this.setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
    }

    @Override
    public Dimension getPreferredSize() {
        return new Dimension(640, 480);
    }

    private static Options parse(String[] args) {
        Options options = new Options();
        boolean modelGiven = false;
        for ( int i = 0; i < args.length; i++ ) {
            switch ( args[i] ) {
              case "--events" -> options.eventsPath = value(args, ++i, "--events");
              case "--commands" -> options.commandsPath = value(args, ++i, "--commands");
              case "--connect" -> {
                String address = value(args, ++i, "--connect");
                int colon = address.lastIndexOf(':');
                if ( colon <= 0 ) {
                    usage("--connect needs host:port");
                }
                options.connectHost = address.substring(0, colon);
                try {
                    options.connectPort = Integer.parseInt(address.substring(colon + 1));
                }
                catch ( NumberFormatException e ) {
                    usage("--connect needs a numeric port");
                }
              }
              case "--select" -> {
                options.selectElementName = value(args, ++i, "--select");
                options.selectType = value(args, ++i, "--select");
              }
              default -> {
                if ( args[i].startsWith("--") || modelGiven ) {
                    usage("unknown argument " + args[i]);
                }
                options.modelPath = args[i];
                modelGiven = true;
              }
            }
        }
        return options;
    }

    private static String value(String[] args, int i, String option) {
        if ( i >= args.length ) {
            usage(option + " needs a value");
        }
        return args[i];
    }

    private static void usage(String problem) {
        System.err.println("Md2MeshExample: " + problem);
        System.err.println("Usage: Md2MeshExample [model.md2] [--events file] " +
            "[--commands file] [--connect host:port] [--select elementName type]");
        System.exit(1);
    }

    /**
    Reads the model, through a monitor that reports its events when `--events`
    or `--connect` ask for them.
    */
    private void loadModel(Options options, Socket socket) throws IOException {
        File modelFile = new File(options.modelPath);
        List<QueuePersistenceEventSink> sinks = new ArrayList<>();
        SocketPersistenceEventReporter fileReporter = null;

        if ( options.eventsPath != null ) {
            QueuePersistenceEventSink sink = new QueuePersistenceEventSink();
            fileReporter = new SocketPersistenceEventReporter(sink,
                new FileOutputStream(options.eventsPath));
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
    private void start(Options options) throws IOException {
        GuiViewerCommandQueue queue = viewer.getCommandQueue();
        Socket socket = null;

        if ( options.connectHost != null ) {
            socket = new Socket(options.connectHost, options.connectPort);
            SocketGuiViewerCommandReceiver receiver =
                new SocketGuiViewerCommandReceiver(queue, socket);
            receiver.start();
            transports.add(receiver);
        }
        if ( options.selectElementName != null ) {
            queue.push(GuiViewerCommand.selectElement(options.selectElementName,
                options.selectType));
        }
        loadModel(options, socket);
        if ( options.commandsPath != null ) {
            GuiViewerCommandFilePoller poller =
                new GuiViewerCommandFilePoller(new File(options.commandsPath));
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
        Options options = parse(args);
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
            f.setVisible(true);
        });
    }
}
