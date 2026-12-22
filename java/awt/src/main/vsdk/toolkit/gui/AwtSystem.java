package vsdk.toolkit.gui;

// Java GUI classes
//import java.awt.event.KeyEvent; // Do not import!
//import java.awt.event.MouseEvent; // Do not import!
import java.awt.Color;
import java.awt.Component;
import java.awt.Graphics;
import java.awt.Font;
import java.awt.image.BufferedImage;
import java.awt.FontMetrics;
import java.awt.Frame;
import java.awt.Rectangle;
import java.awt.font.LineMetrics;
import java.awt.geom.Rectangle2D;

// VitralSDK classes
import vsdk.toolkit.render.LabelImageComposer;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.render.awt.AwtRGBAImageUncompressedRenderer;

/**
This class gives VitralSDK access to GUI operations in the AwtSystem, as
translation of Awt specific events to VitralSDK generalized / portable
events.
*/
public class AwtSystem extends PresentationElement
{
    private static Font font = null;

    /**
    Applies the window system options (`WindowSystemOptions`, the AWT/JOGL
    adapter of doc/commandLineOptions.md §5) to a frame before it is shown:
    size and place from `-geometry` (negative offsets count from the right or
    bottom edge of the screen the frame is on), title from `-title`, and the
    iconified state from `-iconic`. A size that neither `-geometry` nor the
    program gives (default size zero) keeps the frame's current size, as the
    program set it. `-display` is reported as not supported: AWT connects to
    the display that the `DISPLAY` variable names when the Java virtual
    machine starts, so it cannot be chosen afterwards.
    @param frame frame of the program, already filled (`pack` done)
    @param options parsed window system options
    */
    public static void applyWindowSystemOptions(Frame frame, WindowSystemOptions options)
    {
        if ( options.isDisplayGiven() ) {
            Logger.reportMessage(null, Logger.WARNING, "AwtSystem.applyWindowSystemOptions",
                "option '-display' is not supported by AWT (the Java virtual machine reads DISPLAY when it "
                + "starts), ignored");
        }
        int width = options.getWindowWidth();
        int height = options.getWindowHeight();
        if ( width <= 0 ) {
            width = frame.getWidth();
        }
        if ( height <= 0 ) {
            height = frame.getHeight();
        }
        if ( width > 0 && height > 0 && (width != frame.getWidth() || height != frame.getHeight()) ) {
            frame.setSize(width, height);
        }
        final WindowGeometry geometry = options.getGeometry();
        if ( geometry.isPositionGiven() ) {
            final Rectangle screen = frame.getGraphicsConfiguration().getBounds();
            final int x = geometry.resolveX(screen.width, width, frame.getX() - screen.x) + screen.x;
            final int y = geometry.resolveY(screen.height, height, frame.getY() - screen.y) + screen.y;
            frame.setLocation(x, y);
        }
        frame.setTitle(options.getWindowTitle());
        if ( options.isIconic() ) {
            frame.setExtendedState(frame.getExtendedState() | Frame.ICONIFIED);
        }
    }

    /**
    Makes a component deliver every key press to its key listeners as
    VitralSDK commands. AWT uses TAB and SHIFT+TAB to move the focus between
    components and consumes them before key listeners see them, so input
    gizmos (see `InputGizmo`) could not cycle their boxes.
    @param component component that receives keyboard interaction
    */
    public static void enableKeyboardInteraction(Component component)
    {
        component.setFocusTraversalKeysEnabled(false);
    }

    public static MouseEvent awt2vsdkEvent(java.awt.event.MouseEvent eawt)
    {
        MouseEvent evsdk;

        evsdk = new MouseEvent();
        evsdk.setX(eawt.getX());
        evsdk.setY(eawt.getY());
        evsdk.setButton(eawt.getButton());
        evsdk.setModifiers(eawt.getModifiersEx());

        return evsdk;
    }

    public static MouseEvent awt2vsdkEvent(java.awt.event.MouseWheelEvent eawt)
    {
        MouseEvent evsdk;

        evsdk = new MouseEvent();
        evsdk.setX(eawt.getX());
        evsdk.setY(eawt.getY());
        evsdk.setButton(eawt.getButton());
        evsdk.setModifiers(eawt.getModifiersEx());
        evsdk.setClicks(eawt.getWheelRotation());

        return evsdk;
    }

    public static KeyEvent awt2vsdkEvent(java.awt.event.KeyEvent eawt)
    {
        KeyEvent evsdk;

        evsdk = new KeyEvent();
        awt2vsdkEvent(evsdk, eawt);
        return evsdk;
    }

    public static void awt2vsdkEvent(KeyEvent evsdk, java.awt.event.KeyEvent eawt)
    {
        //-----------------------------------------------------------------
        char unicodeId;
        int keycode;

        unicodeId = eawt.getKeyChar();
        keycode = eawt.getKeyCode();

        //-----------------------------------------------------------------
        if ( ((eawt.getModifiersEx()) & java.awt.event.KeyEvent.ALT_DOWN_MASK) != 0x0 ) {
            evsdk.modifierMask |= KeyEvent.MASK_ALT;
        }
        if ( ((eawt.getModifiersEx()) & java.awt.event.KeyEvent.CTRL_DOWN_MASK) != 0x0 ) {
            evsdk.modifierMask |= KeyEvent.MASK_CTRL;
        }
        if ( ((eawt.getModifiersEx()) & java.awt.event.KeyEvent.SHIFT_DOWN_MASK) != 0x0 ) {
            evsdk.modifierMask |= KeyEvent.MASK_SHIFT;
        }

        //-----------------------------------------------------------------
        if ( eawt.getKeyLocation() == java.awt.event.KeyEvent.KEY_LOCATION_NUMPAD ) {
            switch ( keycode ) {
            /*case 110:
                evsdk.keycode = KeyEvent.KEY_NUMPERIOD;
                break;*/
            }
        }

        switch ( keycode ) {
          case java.awt.event.KeyEvent.VK_ESCAPE:
            evsdk.keycode = KeyEvent.KEY_ESC;
            return;
          case java.awt.event.KeyEvent.VK_DIVIDE:
            evsdk.keycode = KeyEvent.KEY_NUMSLASH;
            return;
          case java.awt.event.KeyEvent.VK_MULTIPLY:
            evsdk.keycode = KeyEvent.KEY_NUMASTERISK;
            return;
          case java.awt.event.KeyEvent.VK_SUBTRACT:
            evsdk.keycode = KeyEvent.KEY_NUMMINUS;
            return;
          case java.awt.event.KeyEvent.VK_ADD:
            evsdk.keycode = KeyEvent.KEY_NUMPLUS;
            return;
          case java.awt.event.KeyEvent.VK_DECIMAL:
            evsdk.keycode = KeyEvent.KEY_NUMPERIOD;
            return;
          case java.awt.event.KeyEvent.VK_NUMPAD0:
            evsdk.keycode = KeyEvent.KEY_NUM0;
            return;
          case java.awt.event.KeyEvent.VK_NUMPAD1:
            evsdk.keycode = KeyEvent.KEY_NUM1;
            return;
          case java.awt.event.KeyEvent.VK_NUMPAD2:
            evsdk.keycode = KeyEvent.KEY_NUM2;
            return;
          case java.awt.event.KeyEvent.VK_NUMPAD3:
            evsdk.keycode = KeyEvent.KEY_NUM3;
            return;
          case java.awt.event.KeyEvent.VK_NUMPAD4:
            evsdk.keycode = KeyEvent.KEY_NUM4;
            return;
          case java.awt.event.KeyEvent.VK_NUMPAD5:
            evsdk.keycode = KeyEvent.KEY_NUM5;
            return;
          case java.awt.event.KeyEvent.VK_NUMPAD6:
            evsdk.keycode = KeyEvent.KEY_NUM6;
            return;
          case java.awt.event.KeyEvent.VK_NUMPAD7:
            evsdk.keycode = KeyEvent.KEY_NUM7;
            return;
          case java.awt.event.KeyEvent.VK_NUMPAD8:
            evsdk.keycode = KeyEvent.KEY_NUM8;
            return;
          case java.awt.event.KeyEvent.VK_NUMPAD9:
            evsdk.keycode = KeyEvent.KEY_NUM9;
            return;
          case java.awt.event.KeyEvent.VK_ENTER:
            evsdk.keycode =
                eawt.getKeyLocation() == java.awt.event.KeyEvent.KEY_LOCATION_NUMPAD ?
                KeyEvent.KEY_NUMENTER : KeyEvent.KEY_ENTER;
            break;
          case java.awt.event.KeyEvent.VK_BACK_SPACE:
            evsdk.keycode = KeyEvent.KEY_BACKSPACE;
            break;
          case java.awt.event.KeyEvent.VK_TAB:
            evsdk.keycode = KeyEvent.KEY_TAB;
            break;
          case java.awt.event.KeyEvent.VK_DELETE:
            evsdk.keycode = KeyEvent.KEY_DELETE;
            break;
          case java.awt.event.KeyEvent.VK_EQUALS:
            evsdk.keycode = KeyEvent.KEY_EQUALS;
            break;
          case java.awt.event.KeyEvent.VK_MINUS:
            evsdk.keycode = KeyEvent.KEY_MINUS;
            break;
        }

        evsdk.unicodeId = unicodeId;
        if ( unicodeId == java.awt.event.KeyEvent.CHAR_UNDEFINED ) {
            evsdk.unicodeId = KeyEvent.KEY_NONE;
            switch ( keycode ) {
              case java.awt.event.KeyEvent.VK_F1:
                evsdk.keycode = KeyEvent.KEY_F1;
                break;
              case java.awt.event.KeyEvent.VK_F2:
                evsdk.keycode = KeyEvent.KEY_F2;
                break;
              case java.awt.event.KeyEvent.VK_F3:
                evsdk.keycode = KeyEvent.KEY_F3;
                break;
              case java.awt.event.KeyEvent.VK_F4:
                evsdk.keycode = KeyEvent.KEY_F4;
                break;
              case java.awt.event.KeyEvent.VK_F5:
                evsdk.keycode = KeyEvent.KEY_F5;
                break;
              case java.awt.event.KeyEvent.VK_F6:
                evsdk.keycode = KeyEvent.KEY_F6;
                break;
              case java.awt.event.KeyEvent.VK_F7:
                evsdk.keycode = KeyEvent.KEY_F7;
                break;
              case java.awt.event.KeyEvent.VK_F8:
                evsdk.keycode = KeyEvent.KEY_F8;
                break;
              case java.awt.event.KeyEvent.VK_F9:
                evsdk.keycode = KeyEvent.KEY_F9;
                break;
              case java.awt.event.KeyEvent.VK_F10:
                evsdk.keycode = KeyEvent.KEY_F10;
                break;
              case java.awt.event.KeyEvent.VK_F11:
                evsdk.keycode = KeyEvent.KEY_F11;
                break;
              case java.awt.event.KeyEvent.VK_F12:
                evsdk.keycode = KeyEvent.KEY_F12;
                break;
              case java.awt.event.KeyEvent.VK_PAUSE:
                evsdk.keycode = KeyEvent.KEY_PAUSE;
                break;
              case java.awt.event.KeyEvent.VK_SCROLL_LOCK:
                evsdk.keycode = KeyEvent.KEY_SCROLLLOCK;
                break;
              case java.awt.event.KeyEvent.VK_UP:
                evsdk.keycode = KeyEvent.KEY_UP;
                break;
              case java.awt.event.KeyEvent.VK_DOWN:
                evsdk.keycode = KeyEvent.KEY_DOWN;
                break;
              case java.awt.event.KeyEvent.VK_LEFT:
                evsdk.keycode = KeyEvent.KEY_LEFT;
                break;
              case java.awt.event.KeyEvent.VK_RIGHT:
                evsdk.keycode = KeyEvent.KEY_RIGHT;
                break;
              case java.awt.event.KeyEvent.VK_PAGE_UP:
                evsdk.keycode = KeyEvent.KEY_PAGEUP;
                break;
              case java.awt.event.KeyEvent.VK_PAGE_DOWN:
                evsdk.keycode = KeyEvent.KEY_PAGEDOWN;
                break;
              case java.awt.event.KeyEvent.VK_HOME:
                evsdk.keycode = KeyEvent.KEY_HOME;
                break;
              case java.awt.event.KeyEvent.VK_END:
                evsdk.keycode = KeyEvent.KEY_END;
                break;
              case java.awt.event.KeyEvent.VK_ALT:
                evsdk.keycode = KeyEvent.KEY_LALT;
                break;
              case java.awt.event.KeyEvent.VK_CONTROL:
                evsdk.keycode = KeyEvent.KEY_LCTRL;
                break;
            }
        }
        else {
            switch ( unicodeId ) {
              case 'A':
                evsdk.keycode = KeyEvent.KEY_A;
                break;
              case 'B':
                evsdk.keycode = KeyEvent.KEY_B;
                break;
              case 'C':
                evsdk.keycode = KeyEvent.KEY_C;
                break;
              case 'D':
                evsdk.keycode = KeyEvent.KEY_D;
                break;
              case 'E':
                evsdk.keycode = KeyEvent.KEY_E;
                break;
              case 'F':
                evsdk.keycode = KeyEvent.KEY_F;
                break;
              case 'G':
                evsdk.keycode = KeyEvent.KEY_G;
                break;
              case 'H':
                evsdk.keycode = KeyEvent.KEY_H;
                break;
              case 'I':
                evsdk.keycode = KeyEvent.KEY_I;
                break;
              case 'J':
                evsdk.keycode = KeyEvent.KEY_J;
                break;
              case 'K':
                evsdk.keycode = KeyEvent.KEY_K;
                break;
              case 'L':
                evsdk.keycode = KeyEvent.KEY_L;
                break;
              case 'M':
                evsdk.keycode = KeyEvent.KEY_M;
                break;
              case 'N':
                evsdk.keycode = KeyEvent.KEY_N;
                break;
              case 'O':
                evsdk.keycode = KeyEvent.KEY_O;
                break;
              case 'P':
                evsdk.keycode = KeyEvent.KEY_P;
                break;
              case 'Q':
                evsdk.keycode = KeyEvent.KEY_Q;
                break;
              case 'R':
                evsdk.keycode = KeyEvent.KEY_R;
                break;
              case 'S':
                evsdk.keycode = KeyEvent.KEY_S;
                break;
              case 'T':
                evsdk.keycode = KeyEvent.KEY_T;
                break;
              case 'U':
                evsdk.keycode = KeyEvent.KEY_U;
                break;
              case 'V':
                evsdk.keycode = KeyEvent.KEY_V;
                break;
              case 'W':
                evsdk.keycode = KeyEvent.KEY_W;
                break;
              case 'X':
                evsdk.keycode = KeyEvent.KEY_X;
                break;
              case 'Y':
                evsdk.keycode = KeyEvent.KEY_Y;
                break;
              case 'Z':
                evsdk.keycode = KeyEvent.KEY_Z;
                break;
              case 'a':
                evsdk.keycode = KeyEvent.KEY_a;
                break;
              case 'b':
                evsdk.keycode = KeyEvent.KEY_b;
                break;
              case 'c':
                evsdk.keycode = KeyEvent.KEY_c;
                break;
              case 'd':
                evsdk.keycode = KeyEvent.KEY_d;
                break;
              case 'e':
                evsdk.keycode = KeyEvent.KEY_e;
                break;
              case 'f':
                evsdk.keycode = KeyEvent.KEY_f;
                break;
              case 'g':
                evsdk.keycode = KeyEvent.KEY_g;
                break;
              case 'h':
                evsdk.keycode = KeyEvent.KEY_h;
                break;
              case 'i':
                evsdk.keycode = KeyEvent.KEY_i;
                break;
              case 'j':
                evsdk.keycode = KeyEvent.KEY_j;
                break;
              case 'k':
                evsdk.keycode = KeyEvent.KEY_k;
                break;
              case 'l':
                evsdk.keycode = KeyEvent.KEY_l;
                break;
              case 'm':
                evsdk.keycode = KeyEvent.KEY_m;
                break;
              case 'n':
                evsdk.keycode = KeyEvent.KEY_n;
                break;
              case 'o':
                evsdk.keycode = KeyEvent.KEY_o;
                break;
              case 'p':
                evsdk.keycode = KeyEvent.KEY_p;
                break;
              case 'q':
                evsdk.keycode = KeyEvent.KEY_q;
                break;
              case 'r':
                evsdk.keycode = KeyEvent.KEY_r;
                break;
              case 's':
                evsdk.keycode = KeyEvent.KEY_s;
                break;
              case 't':
                evsdk.keycode = KeyEvent.KEY_t;
                break;
              case 'u':
                evsdk.keycode = KeyEvent.KEY_u;
                break;
              case 'v':
                evsdk.keycode = KeyEvent.KEY_v;
                break;
              case 'w':
                evsdk.keycode = KeyEvent.KEY_w;
                break;
              case 'x':
                evsdk.keycode = KeyEvent.KEY_x;
                break;
              case 'y':
                evsdk.keycode = KeyEvent.KEY_y;
                break;
              case 'z':
                evsdk.keycode = KeyEvent.KEY_z;
                break;
              case '0':
                evsdk.keycode = KeyEvent.KEY_0;
                break;
              case '1':
                evsdk.keycode = KeyEvent.KEY_1;
                break;
              case '2':
                evsdk.keycode = KeyEvent.KEY_2;
                break;
              case '3':
                evsdk.keycode = KeyEvent.KEY_3;
                break;
              case '4':
                evsdk.keycode = KeyEvent.KEY_4;
                break;
              case '5':
                evsdk.keycode = KeyEvent.KEY_5;
                break;
              case '6':
                evsdk.keycode = KeyEvent.KEY_6;
                break;
              case '7':
                evsdk.keycode = KeyEvent.KEY_7;
                break;
              case '8':
                evsdk.keycode = KeyEvent.KEY_8;
                break;
              case '9':
                evsdk.keycode = KeyEvent.KEY_9;
                break;
              case ',':
                evsdk.keycode = KeyEvent.KEY_COMMA;
                break;
              case '.':
                evsdk.keycode = KeyEvent.KEY_PERIOD;
                break;
              case ' ':
                evsdk.keycode = KeyEvent.KEY_SPACE;
                break;
              case ';':
                evsdk.keycode = KeyEvent.KEY_SEMICOLON;
                break;
              case '\'':
                evsdk.keycode = KeyEvent.KEY_APOSTROPHE;
                break;
              case '`':
                evsdk.keycode = KeyEvent.KEY_GRAVE;
                break;
              case '[':
                evsdk.keycode = KeyEvent.KEY_LEFTBRACKET;
                break;
              case ']':
                evsdk.keycode = KeyEvent.KEY_RIGHTBRACKET;
                break;
              case '\\':
                evsdk.keycode = KeyEvent.KEY_BACKSLASH;
                break;
              case '/':
                evsdk.keycode = KeyEvent.KEY_SLASH;
                break;
              case '\n':
                evsdk.keycode = KeyEvent.KEY_ENTER;
                break;
              case '\b':
                evsdk.keycode = KeyEvent.KEY_BACKSPACE;
                break;
            }
        }
    }

    public static RGBAImageUncompressed calculateLabelImage(String label, ColorRgb color,
						Font newfont)
    {
        font = newfont;
        return calculateLabelImage(label, color);
    }

    public static RGBAImageUncompressed calculateLabelImage(String label, ColorRgb color)
    {
        return calculateLabelImage(label, color, 14);
    }

    public static RGBAImageUncompressed calculateLabelImageBordered(
        String label, ColorRgb colorForeground, ColorRgb colorBackground,
        int fontSize)
    {
        font = new Font("Arial", Font.PLAIN, fontSize);

        return calculateLabelImageBordered(
            label, colorForeground, colorBackground, fontSize, font);
    }

    public static RGBAImageUncompressed calculateLabelImage(
        String label, ColorRgb color, int fontSize)
    {
        font = new Font("Arial", Font.PLAIN, fontSize);

        return calculateLabelImage(label, color, fontSize, font);
    }

    public static RGBAImageUncompressed calculateLabelImage(
        String label, ColorRgb color, int fontSize, Font newFont)
    {

        font = newFont;
        Rectangle ri;

        //-----------------------------------------------------------------

        //- Obtain an offline Java2D graphics context ---------------------
        RGBAImageUncompressed tmpImage;
        tmpImage = new RGBAImageUncompressed();
        tmpImage.init(1, 1);

        BufferedImage bi;
        Graphics offlineContext;

        bi = AwtRGBAImageUncompressedRenderer.exportToAwtBufferedImage(tmpImage);
        offlineContext = bi.getGraphics();
        offlineContext.setFont(font);
        FontMetrics fm = offlineContext.getFontMetrics();

        //- Calculate the required image area for current label & font ----
        Rectangle2D r = fm.getStringBounds(label, offlineContext);
        ri = r.getBounds();

        LineMetrics metrics;
        int up;

        metrics = fm.getLineMetrics(label, offlineContext);

        up = (int)(Math.ceil(metrics.getAscent()));

        //- Calculate label image -----------------------------------------
        RGBAImageUncompressed labelImage;
        labelImage = new RGBAImageUncompressed();
        labelImage.init(ri.width, ri.height);
        labelImage = fillImageWithText(labelImage, color, label, 0, up);

        return labelImage;
    }

    public static RGBAImageUncompressed calculateLabelImageBordered(
        String label, ColorRgb colorFg, ColorRgb colorBg,
        int fontSize, Font newFont)
    {
        font = newFont;
        Rectangle ri;

        //-----------------------------------------------------------------

        //- Obtain an offline Java2D graphics context ---------------------
        RGBAImageUncompressed tmpImage;
        tmpImage = new RGBAImageUncompressed();
        tmpImage.init(1, 1);

        BufferedImage bi;
        Graphics offlineContext;

        bi = AwtRGBAImageUncompressedRenderer.exportToAwtBufferedImage(tmpImage);
        offlineContext = bi.getGraphics();
        offlineContext.setFont(font);
        FontMetrics fm = offlineContext.getFontMetrics();

        //- Calculate the required image area for current label & font ----
        Rectangle2D r = fm.getStringBounds(label, offlineContext);
        ri = r.getBounds();

        LineMetrics metrics;
        int up;

        metrics = fm.getLineMetrics(label, offlineContext);

        up = (int)(Math.ceil(metrics.getAscent()));

        //- Calculate label image -----------------------------------------
        RGBAImageUncompressed labelImage;
        labelImage = new RGBAImageUncompressed();
        // Passes of `LabelImageComposer`: the border, then the text
        labelImage.init(ri.width + LabelImageComposer.BORDER_GROWTH,
            ri.height + LabelImageComposer.BORDER_GROWTH);
        for ( int[] offset : LabelImageComposer.BORDER_PASS_OFFSETS ) {
            labelImage = fillImageWithText(labelImage, colorBg, label,
                offset[0], up + offset[1]);
        }
        labelImage = fillImageWithText(labelImage, colorFg, label,
            LabelImageComposer.BORDER_FOREGROUND_OFFSET[0],
            up + LabelImageComposer.BORDER_FOREGROUND_OFFSET[1]);

        return labelImage;
    }

    private static RGBAImageUncompressed fillImageWithText(
        RGBAImageUncompressed labelImage, ColorRgb color, String label, int dx, int dy) {
        BufferedImage bi;
        Graphics offlineContext;
        bi = AwtRGBAImageUncompressedRenderer.exportToAwtBufferedImage(labelImage);
        offlineContext = bi.getGraphics();
        offlineContext.setFont(font);
        offlineContext.setColor(
            new Color((float)color.r(), (float)color.g(), (float)color.b()));
        offlineContext.drawString(label, dx, dy);
        AwtRGBAImageUncompressedRenderer.importFromAwtBufferedImage(bi, labelImage);
        return labelImage;
    }
}
