package vsdk.toolkit.gui.feedback;

import java.io.ByteArrayOutputStream;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;
import java.util.Locale;

/**
Support for the tests of the progress monitors that write to the console.
*/
public final class ConsoleCapture
{
    private ConsoleCapture()
    {
    }

    /**
    @param action operation that writes to the standard output
    @return what it wrote, with the number format of `Locale.ROOT`
    */
    public static String outputOf(Runnable action)
    {
        final ByteArrayOutputStream captured = new ByteArrayOutputStream();
        final PrintStream previousOutput = System.out;
        final Locale previousLocale = Locale.getDefault();
        System.setOut(new PrintStream(captured, true, StandardCharsets.UTF_8));
        Locale.setDefault(Locale.ROOT);
        try {
            action.run();
        }
        finally {
            Locale.setDefault(previousLocale);
            System.setOut(previousOutput);
        }
        return captured.toString(StandardCharsets.UTF_8).replace(System.lineSeparator(), "\n");
    }
}
