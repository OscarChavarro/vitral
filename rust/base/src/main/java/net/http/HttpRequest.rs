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

/// Whether a text is the name of a header or a method (a `token` of RFC 7230).
fn isToken(text: &String) -> bool {
    let isPart = |c: &u8| c.is_ascii_alphanumeric() || b"!#$%&'*+-.^_`|~".contains(c);
    !text.isEmpty() && text.c_str().iter().all(isPart)
}

/// Whether a text is the value of a header, that has no control characters: a line break
/// would let it add other headers.
fn isHeaderValue(text: &String) -> bool {
    text.c_str().iter().all(|&c| c == b'\t' || !c.is_ascii_control())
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

    /// Adds a header. An error when the name has a character that is not of a name, or
    /// the value a line break or another control character.
    pub fn header(
        &mut self,
        name: impl AsRef<[u8]>,
        value: impl AsRef<[u8]>,
    ) -> Result<&mut HttpRequest, IllegalArgumentException> {
        let name = String::from(name.as_ref());
        let value = String::from(value.as_ref());
        if !isToken(&name) {
            return Err(IllegalArgumentException::new(
                String::from("invalid header name: \"") + name + "\"",
            ));
        }
        if !isHeaderValue(&value) {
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
    /// when the name is empty or has a character that is not of a name.
    pub fn method_String_String(
        &mut self,
        name: impl AsRef<[u8]>,
        bodyText: impl AsRef<[u8]>,
    ) -> Result<&mut HttpRequest, IllegalArgumentException> {
        let name = String::from(name.as_ref());
        if name.isEmpty() {
            return Err(IllegalArgumentException::new("illegal method <empty string>"));
        }
        if !isToken(&name) {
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
