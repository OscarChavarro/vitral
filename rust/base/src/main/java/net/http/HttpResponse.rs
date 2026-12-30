use crate::java::lang::String;

/// Emulation of `java.net.http.HttpResponse<String>`: the answer of a server, whose body
/// is a text.
#[derive(Clone, Default)]
pub struct HttpResponse {
    status: i32,
    /// Lines of the header, each one ended by "\r\n".
    headers: String,
    text: String,
}

impl HttpResponse {
    pub fn new() -> HttpResponse {
        HttpResponse::default()
    }

    pub fn new_int_String_String(status: i32, headers: impl AsRef<[u8]>, text: impl AsRef<[u8]>) -> HttpResponse {
        HttpResponse {
            status,
            headers: String::from(headers.as_ref()),
            text: String::from(text.as_ref()),
        }
    }

    pub fn statusCode(&self) -> i32 {
        self.status
    }

    pub fn body(&self) -> &String {
        &self.text
    }

    /// The first value of a header, or an empty text when the answer does not have it.
    ///
    /// `name`: name of the header, in any case.
    pub fn firstHeaderValue(&self, name: impl AsRef<[u8]>) -> String {
        let headers = &self.headers;
        let mut start = 0;
        while start < headers.length() {
            let mut end = headers.indexOf_int('\n', start);
            if end < 0 {
                end = headers.length();
            }
            let line = headers.substring_int(start, end);
            let colon = line.indexOf(':');
            if colon > 0 && line.substring_int(0, colon).equalsIgnoreCase(name.as_ref()) {
                return line.substring(colon + 1).trim();
            }
            start = end + 1;
        }
        String::new()
    }
}
