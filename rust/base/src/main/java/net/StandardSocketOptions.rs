use crate::java::net::SocketOption;

/// Emulation of `java.net.StandardSocketOptions`, the option that `DatagramChannel`
/// needs.
///
/// Deviation from Java: the name ends in `_OPTION`, as in C++, where `SO_BROADCAST` is a
/// macro of the system.
pub struct StandardSocketOptions;

/// One object, as an option is compared by identity.
static BROADCAST: SocketOption<bool> = SocketOption::new("SO_BROADCAST");

impl StandardSocketOptions {
    /// Datagrams may be sent to a broadcast address.
    pub const SO_BROADCAST_OPTION: &'static SocketOption<bool> = &BROADCAST;
}
