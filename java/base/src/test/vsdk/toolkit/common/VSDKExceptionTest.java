package vsdk.toolkit.common;

import java.io.IOException;
import java.io.Serial;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class VSDKExceptionTest
{
    private static final class SampleException extends VSDKException
    {
        @Serial private static final long serialVersionUID = 20261204L;

        private SampleException() { super(); }
        private SampleException(String message) { super(message); }
        private SampleException(String message, Throwable cause) { super(message, cause); }
        private SampleException(Throwable cause) { super(cause); }
    }

    @Test
    void given_messageAndCause_when_constructed_then_theyFollowTheJavaExceptionContract()
    {
        // 1. Arrange
        final IOException cause = new IOException("disk full");

        // Action
        final VSDKException empty = new SampleException();
        final VSDKException withMessage = new SampleException("can not write");
        final VSDKException complete = new SampleException("can not write", cause);
        final VSDKException withCause = new SampleException(cause);

        // Assert
        assertThat(empty).hasMessage(null).hasNoCause();
        assertThat(withMessage).hasMessage("can not write").hasNoCause();
        assertThat(complete).hasMessage("can not write").hasCause(cause);
        assertThat(withCause).hasMessageContaining("disk full").hasCause(cause);
        assertThat(complete).isNotInstanceOf(RuntimeException.class);
    }
}
