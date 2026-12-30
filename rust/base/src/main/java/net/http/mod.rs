//! Package `java.net.http`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "HttpClient.rs"]
mod HttpClient_module;
#[path = "HttpRequest.rs"]
mod HttpRequest_module;
#[path = "HttpResponse.rs"]
mod HttpResponse_module;
#[path = "WebSocket.rs"]
mod WebSocket_module;
#[path = "_CNumber.rs"]
mod _CNumber_module;
#[path = "_WebSocketConnection.rs"]
mod _WebSocketConnection_module;

pub use _CNumber_module::*;
pub use _WebSocketConnection_module::*;
pub use HttpClient_module::*;
pub use HttpRequest_module::*;
pub use HttpResponse_module::*;
pub use WebSocket_module::*;
