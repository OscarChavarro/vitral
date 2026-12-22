// Java basic classes

import java.net.Socket;
import java.net.ServerSocket;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.io.IOException;

// VitralSDK classes
import vsdk.toolkit.common.commandLineOptions.CommandLineParseResult;
import vsdk.toolkit.common.commandLineOptions.CommandLineParser;
import vsdk.toolkit.common.commandLineOptions.IntegerOption;
import vsdk.toolkit.common.commandLineOptions.CommandLineOptionGroup;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.environment.scene.SimpleSceneSnapshot;
import vsdk.toolkit.environment.camera.CameraSnapshot;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.gui.feedback.ProgressMonitorConsole;
import vsdk.toolkit.render.raytracing.SimpleRaytracer;

class VitralVisualizationServerProtocol implements Runnable
{
    private Socket socket;
    private SimpleScene theScene;
    private SimpleRaytracer visualizationEngine;
    private RendererConfiguration rendererConfiguration;
    private RGBImageUncompressed theResultingImage;
    private ProgressMonitorConsole reporter;
    private int id;
    private int startX;
    private int startY;
    private int endX;
    private int endY;

    private int readInt32BE(InputStream is) throws Exception
    {
        long value = FilePersistenceElement.readLongBE(is);
        if ( value < Integer.MIN_VALUE || value > Integer.MAX_VALUE ) {
            throw new IOException("Value out of 32-bit range: " + value);
        }
        return (int)value;
    }

    public VitralVisualizationServerProtocol(Socket socket)
    {
        this.socket = socket;
        theScene = null;
        visualizationEngine = new SimpleRaytracer();
        rendererConfiguration = new RendererConfiguration();
        theResultingImage = new RGBImageUncompressed();
        id = 0;
        startX = 0;
        startY = 0;
        endX = 100;
        endY = 100;
    }

    /**
    This method implements current protocol.
    The input array is a petition string. Current supported petition strings
    are:
      - ping
      - scene: after this command is recieved, it is expected a serialized
        java object containing a SimpleScene.
      - render
      - id
      - x0
      - y0
      - x1
      - y1
    Current selected data is extracted from selected object (if one object is
    selected) or from current camera if no object is selected.

    The output array is a codified binary answer containing two parts: a byte
    identifying the data type returned and a series of bytes containing
    the data itself.  The current supported packets are:
      - 1 - empty answer
      - 2 - double answer followed by 4 bytes of big endian double number
      - 3 - Vector3Dd answer followed by 12 bytes of big endian vector data
      - 4 - Quaterniond answer followed by 16 bytes of big endian quaternion data
      - 5 - String answer followed by zero terminated string
      - 6 - Image answer... (?)
    */
    private byte[] servePetition(String in, InputStream is, OutputStream os) throws Exception
    {
        //-----------------------------------------------------------------
        byte[] out = new byte[5];

        //-----------------------------------------------------------------
        if ( in.equals("ping") ) {
            out = new byte[1];
            out[0] = 1;
        }
        else if ( in.equals("id") ) {
            id = readInt32BE(is);
            System.out.println("Server set to id " + id);
            out = new byte[1];
            out[0] = 1;
        }
        else if ( in.equals("x0") ) {
            startX = readInt32BE(is);
            out = new byte[1];
            out[0] = 1;
        }
        else if ( in.equals("y0") ) {
            startY = readInt32BE(is);
            out = new byte[1];
            out[0] = 1;
        }
        else if ( in.equals("x1") ) {
            endX = readInt32BE(is);
            out = new byte[1];
            out[0] = 1;
        }
        else if ( in.equals("y1") ) {
            endY = readInt32BE(is);
            out = new byte[1];
            out[0] = 1;
        }
        else if ( in.equals("scene") ) {
            ObjectInputStream inserializer;
            inserializer = new ObjectInputStream(is);
            theScene = (SimpleScene)inserializer.readObject();
            System.out.println("SCENE RECIEVED!");
            out = new byte[1];
            out[0] = 1;
        }
        else if ( in.equals("render") ) {
            if ( theScene != null ) {
                theResultingImage.init(endX - startX, endY - startY);
                reporter = null; //new ProgressMonitorConsole();
                CameraSnapshot cameraSnapshot =
                    theScene.getActiveCamera().exportToCameraSnapshot();
                SimpleSceneSnapshot sceneSnapshot =
                    theScene.exportToSimpleSceneSnapshot(
                        cameraSnapshot,
                        theScene.getActiveBackground());

                visualizationEngine.execute(
                                theResultingImage,
                                rendererConfiguration,
                                sceneSnapshot,
                                reporter, null,
                                startX, startY, endX, endY);
                System.out.println("SCENE RAYTRACED!");
                System.out.printf("Extends: <%d, %d> - <%d, %d>\n", startX, startY, endX, endY);
                ObjectOutputStream oos = new ObjectOutputStream(os);
                oos.writeObject(theResultingImage);
                oos.flush();

                /*
                File fd = new File("distributed" + id + ".png");
                if ( !ImagePersistence.exportPNG(fd, theResultingImage) ) {
                    System.err.println("Error grabando la imagen!!");
                }
                */
                out = new byte[1];
                out[0] = 1;
            }
        }
        //-----------------------------------------------------------------
        //String msg = "HOLA";
        //int i;
        //for ( i = 0; i < msg.length(); i++ ) {
        //    out[i] = (byte)msg.charAt(i);
        //}
        //out[i] = 0;

        return out;
    }

    public void run()
    {
        InputStream is;
        OutputStream os;
        String msg;

        System.out.println("Creating new connection with TCP client!");

        try {
            is = socket.getInputStream();
            os = socket.getOutputStream();
            while ( true ) {
                msg = FilePersistenceElement.readAsciiString(is);
                //System.out.println("Recieved: " + msg);
                if ( msg != null && !msg.equals("") ) {
                    os.write(servePetition(msg, is, os));
                }
                else {
                    System.out.println("Connection dropped!");
                    return;
                }
            }
        }
        catch ( Exception e ) {
            System.err.println("Error on VitralCommandServerProtocol!");
            System.err.println(e);
        }
    }

}

/**
The options of the server: the TCP port where it waits for the clients
*/
final class RaytracerDistributedServerOptions extends CommandLineOptionGroup
{
    private static final int DEFAULT_PORT = 1234;
    private static final int MAXIMUM_PORT = 65535;

    private final IntegerOption port;

    RaytracerDistributedServerOptions()
    {
        super("server", "Server options");
        port = new IntegerOption("port", "N", "TCP port where the server waits for the clients.", DEFAULT_PORT);
        port.setRange(1, MAXIMUM_PORT);
        addOption(port);
    }

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser parser)
    {
        parser.setDescription("Waits for the clients of RaytracerDistributed and renders, with the VITRAL "
            + "raytracer, the parts of the scene that they send.");
        parser.enablePrintConfiguration();
        parser.addGroup(this);
    }

    int getPort()
    {
        return port.getValue();
    }
}

public class RaytracerDistributedServer implements Runnable
{
    private int tcpPort;
    public RaytracerDistributedServer(int port)
    {
        tcpPort = port;
        Thread networkThread = new Thread(this);
        networkThread.start();
    }

    public void run()
    {
        ServerSocket ss;
        Socket cs;
        VitralVisualizationServerProtocol listener;

        System.out.println("Waiting for connections on TCP port " + tcpPort);
        try {
            ss = new ServerSocket(tcpPort);
            while ( true ) {
                cs = ss.accept();
                listener = new VitralVisualizationServerProtocol(cs);
                Thread listenerThread;
                listenerThread = new Thread(listener);
                listenerThread.start();
            }
        }
        catch ( Exception e ) {
            System.err.println("Error in VitralVisualizationServer communications!");
            System.err.println(e);
        }
    }

    public static void main(String args[])
    {
        RaytracerDistributedServerOptions options = new RaytracerDistributedServerOptions();
        CommandLineParser parser = new CommandLineParser("RaytracerDistributedServer", "[options]");
        options.configure(parser);
        CommandLineParseResult result = parser.parse(args);
        int[] exitCode = {0};
        if ( CommandLineParser.reportOutcome(parser, result, exitCode) ) {
            System.exit(exitCode[0]);
        }

        RaytracerDistributedServer instance;
        instance = new RaytracerDistributedServer(options.getPort());
    }

}
