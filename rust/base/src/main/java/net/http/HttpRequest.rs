use crate::java::lang::{IllegalArgumentException, String};

/// Emulation of `java.net.http.HttpRequest`: what an `HttpClient` asks a server.
#[derive(Clone)]
pub struct HttpRequest {
    url: String,
    verb: String,
    /// Lines of the header, each one ended by "\r\n".
    headers: String,
    body: String,
}

impl HttpRequest {
    /// A `GET` of an address `http://host[:port][/path]`.
    pub fn new(url: impl AsRef<[u8]>) -> HttpRequest {
        HttpRequest {
            url: String::from(url.as_ref()),
            verb: String::from("GET"),
            headers: String::new(),
            body: String::new(),
        }
    }

    /// Adds a header. An error when it has a line break.
    pub fn header(
        &mut self,
        name: impl AsRef<[u8]>,
        value: impl AsRef<[u8]>,
    ) -> Result<&mut HttpRequest, IllegalArgumentException> {
        let name = String::from(name.as_ref());
        let value = String::from(value.as_ref());
        // A line break would let the value add other headers
        if name.isEmpty() || name.indexOf(':') >= 0 || name.indexOf('\n') >= 0 || name.indexOf('\r') >= 0 {
            return Err(IllegalArgumentException::new(
                String::from("invalid header name: \"") + name + "\"",
            ));
        }
        if value.indexOf('\n') >= 0 || value.indexOf('\r') >= 0 {
            return Err(IllegalArgumentException::new(
                String::from("invalid header value: \"") + value + "\"",
            ));
        }
        self.headers += name;
        self.headers += ": ";
        self.headers += value;
        self.headers += "\r\n";
        Ok(self)
    }

    /// Changes the method of the request, i.e. to `POST`, with the text to send. An error
    /// when the name has blanks or is empty.
    pub fn method_String_String(
        &mut self,
        name: impl AsRef<[u8]>,
        bodyText: impl AsRef<[u8]>,
    ) -> Result<&mut HttpRequest, IllegalArgumentException> {
        let name = String::from(name.as_ref());
        if name.isEmpty() || name.indexOf(' ') >= 0 || name.indexOf('\n') >= 0 || name.indexOf('\r') >= 0 {
            return Err(IllegalArgumentException::new(
                String::from("illegal method \"") + name + "\"",
            ));
        }
        self.verb = name;
        self.body = String::from(bodyText.as_ref());
        Ok(self)
    }

    pub fn uri(&self) -> &String {
        &self.url
    }

    pub fn method(&self) -> &String {
        &self.verb
    }

    pub fn getHeaders(&self) -> &String {
        &self.headers
    }

    pub fn getBody(&self) -> &String {
        &self.body
    }
}
