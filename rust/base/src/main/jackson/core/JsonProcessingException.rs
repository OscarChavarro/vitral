use crate::java::io::IOException;
use crate::java::lang::{Exception, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of Jackson's `com.fasterxml.jackson.core.JsonProcessingException`,
    /// the error of a text that is not a JSON document. As in Jackson, it is an
    /// `IOException`.
    ///
    /// C++ port note: `ObjectMapper` does not throw it (see its
    /// `getReadProblem`); the classes whose Java version lets it pass, as
    /// `GuiPersistence`, throw it themselves.
    JsonProcessingException, "com.fasterxml.jackson.core.JsonProcessingException", IOException, Exception, Throwable
);
