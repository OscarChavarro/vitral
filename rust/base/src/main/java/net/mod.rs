//! Package `java.net`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

pub mod http;

#[path = "BindException.rs"]
mod BindException_module;
#[path = "ConnectException.rs"]
mod ConnectException_module;
#[path = "DatagramPacket.rs"]
mod DatagramPacket_module;
#[path = "DatagramSocket.rs"]
mod DatagramSocket_module;
#[path = "InetAddress.rs"]
mod InetAddress_module;
#[path = "InetSocketAddress.rs"]
mod InetSocketAddress_module;
#[path = "ServerSocket.rs"]
mod ServerSocket_module;
#[path = "SocketException.rs"]
mod SocketException_module;
#[path = "SocketOption.rs"]
mod SocketOption_module;
#[path = "SocketTimeoutException.rs"]
mod SocketTimeoutException_module;
#[path = "Socket.rs"]
mod Socket_module;
#[path = "StandardSocketOptions.rs"]
mod StandardSocketOptions_module;
#[path = "UnknownHostException.rs"]
mod UnknownHostException_module;
#[path = "_InterruptibleSocket.rs"]
mod _InterruptibleSocket_module;
#[path = "_SocketDescriptor.rs"]
mod _SocketDescriptor_module;
#[path = "_SocketInputStream.rs"]
mod _SocketInputStream_module;
#[path = "_SocketOutputStream.rs"]
mod _SocketOutputStream_module;

pub use _InterruptibleSocket_module::*;
pub use _SocketDescriptor_module::*;
pub use _SocketInputStream_module::*;
pub use _SocketOutputStream_module::*;
pub use BindException_module::*;
pub use ConnectException_module::*;
pub use DatagramPacket_module::*;
pub use DatagramSocket_module::*;
pub use InetAddress_module::*;
pub use InetSocketAddress_module::*;
pub use ServerSocket_module::*;
pub use Socket_module::*;
pub use SocketException_module::*;
pub use SocketOption_module::*;
pub use SocketTimeoutException_module::*;
pub use StandardSocketOptions_module::*;
pub use UnknownHostException_module::*;
