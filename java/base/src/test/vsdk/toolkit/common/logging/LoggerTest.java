package vsdk.toolkit.common.logging;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.NullAndEmptySource;
import org.junit.jupiter.params.provider.ValueSource;

import vsdk.toolkit.common.VSDKFatalException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatCode;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.catchThrowable;

class LoggerTest
{
    private PrintStream previousError;
    private boolean previousSystemExit;
    private ByteArrayOutputStream captured;

    @BeforeEach
    void captureStandardError()
    {
        previousError = System.err;
        previousSystemExit = Logger.isWithSystemExit();
        captured = new ByteArrayOutputStream();
        System.setErr(new PrintStream(captured, true, StandardCharsets.UTF_8));
    }

    @AfterEach
    void restoreGlobalState()
    {
        System.setErr(previousError);
        Logger.setWithSystemExit(previousSystemExit);
        Logger.setWithFatalExceptions(true);
        Logger.setOutput(null);
    }

    private String report()
    {
        return captured.toString(StandardCharsets.UTF_8);
    }

    @ParameterizedTest
    @ValueSource(ints = {Logger.WARNING, Logger.ERROR})
    void given_nonFatalLevel_when_reportMessage_then_itIsOnlyWritten(int level)
    {
        // Action
        Logger.reportMessage(this, level, "LoggerTest.sample", "the sample message");

        // Assert
        assertThat(report())
            .contains(LoggerTest.class.getName())
            .contains("LoggerTest.sample")
            .contains("the sample message")
            .doesNotContain("suspended");
    }

    @Test
    void given_noSourceObject_when_reportMessage_then_staticContextIsReported()
    {
        // Action
        Logger.reportMessage(null, Logger.WARNING, "LoggerTest.sample", "the sample message");

        // Assert
        assertThat(report()).contains("static context").contains("the sample message");
    }

    @Test
    void given_exception_when_reportMessageWithException_then_itsClassMessageAndStackAreWritten()
    {
        // 1. Arrange
        final IOException cause = new IOException("disk full");

        // Action
        Logger.reportMessageWithException(
            this, Logger.ERROR, "LoggerTest.sample", "the sample message", cause);

        // Assert
        assertThat(report())
            .contains(LoggerTest.class.getName())
            .contains("LoggerTest.sample")
            .contains("the sample message")
            .contains(IOException.class.getName())
            .contains("disk full")
            .contains(cause.getStackTrace()[0].toString())
            .doesNotContain("suspended");
    }

    @Test
    void given_noExceptionNorSource_when_reportMessageWithException_then_theyAreReportedAsMissing()
    {
        // Action
        Logger.reportMessageWithException(
            null, Logger.WARNING, "LoggerTest.sample", "the sample message", null);

        // Assert
        assertThat(report())
            .contains("static context")
            .contains("the sample message")
            .contains("exception is null");
    }

    @Test
    void given_fatalLevelWithException_when_reported_then_itIsRaisedWithItsCause()
    {
        // 1. Arrange
        final IOException cause = new IOException("disk full");

        // Action / Assert
        assertThatThrownBy(() -> Logger.reportMessageWithException(
            this, Logger.FATAL_ERROR, "LoggerTest.sample", "the sample message", cause))
            .isInstanceOf(VSDKFatalException.class)
            .hasMessageContaining("LoggerTest.sample")
            .hasMessageContaining("the sample message")
            .hasCause(cause);
        assertThat(report()).contains("suspended").contains("disk full");
    }

    @ParameterizedTest
    @NullAndEmptySource
    void given_fatalLevelWithoutTexts_when_reported_then_theMessageIsStillMeaningful(String text)
    {
        // Action / Assert
        assertThatThrownBy(() -> Logger.reportMessage(null, Logger.FATAL_ERROR, text, text))
            .isInstanceOf(VSDKFatalException.class)
            .hasMessage("VSDK fatal error")
            .hasNoCause();
    }

    /**
    Documented in `VSDK.setWithSystemExit`: any of both switches asks for the
    exception, and with both off a fatal error is only logged.
    */
    @ParameterizedTest
    @CsvSource({
        "true, true, true",
        "true, false, true",
        "false, true, true",
        "false, false, false"
    })
    void given_fatalErrorSwitches_when_fatalErrorIsReported_then_onlyBothOffSilenceTheException(
        boolean withSystemExit, boolean withFatalExceptions, boolean raised)
    {
        // 1. Arrange
        Logger.setWithSystemExit(withSystemExit);
        Logger.setWithFatalExceptions(withFatalExceptions);

        // Action
        final Throwable thrown = catchThrowable(
            () -> Logger.reportMessage(this, Logger.FATAL_ERROR, "LoggerTest.sample", "message"));

        // Assert
        assertThat(Logger.isWithSystemExit()).isEqualTo(withSystemExit);
        assertThat(thrown != null).isEqualTo(raised);
        assertThat(report()).contains("suspended");
    }

    @Test
    void given_bothSwitchesOff_when_fatalExceptionIsReported_then_executionContinues()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);

        // Action / Assert
        assertThatCode(() -> Logger.reportMessageWithException(
            this, Logger.FATAL_ERROR, "LoggerTest.sample", "message", null))
            .doesNotThrowAnyException();
    }

    @Test
    void given_noOutput_when_reportMessage_then_itGoesToStandardError()
    {
        // Action
        Logger.reportMessage(this, Logger.WARNING, "LoggerTest.sample", "the default output");

        // Assert
        assertThat(Logger.getOutput()).isNull();
        assertThat(report()).contains("the default output");
    }

    @Test
    void given_openLog_when_reportMessageWithException_then_everyLineGoesToTheLog()
    {
        // 1. Arrange
        final ByteArrayOutputStream file = new ByteArrayOutputStream();
        final LogFile log = new LogFile();
        log.open(file);
        Logger.setOutput(log);

        // Action
        Logger.reportMessageWithException(this, Logger.ERROR, "LoggerTest.sample", "into the log",
            new IOException("the cause"));

        // Assert
        final String text = file.toString(StandardCharsets.UTF_8);
        assertThat(text).contains("into the log").contains("the cause").contains(LoggerTest.class.getName());
        assertThat(text).endsWith("---------------------------------------------------------------------------\n");
        assertThat(report()).isEmpty();
    }

    @Test
    void given_closedLog_when_reportMessage_then_itGoesToStandardErrorAgain()
    {
        // 1. Arrange
        final LogFile log = new LogFile();
        log.open(new ByteArrayOutputStream());
        Logger.setOutput(log);
        log.close();

        // Action
        Logger.reportMessage(null, Logger.WARNING, "LoggerTest.sample", "after the log");

        // Assert
        assertThat(report()).contains("after the log");
    }
}
