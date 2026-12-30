use std::net::{SocketAddr, SocketAddrV4};

use crate::java::lang::IllegalArgumentException;
use crate::java::net::InetAddress;

/// Emulation of `java.net.InetSocketAddress`: a port of a host. As `InetAddress`, it is
/// immutable and it is used by value.
///
/// Deviation from Java: the host is always an IP address (the names are resolved with
/// `InetAddress::getByName`), so no address is unresolved, and there is no
/// `SocketAddress`, since it is the only type of address.
#[derive(Clone, Debug)]
pub struct InetSocketAddress {
    address: InetAddress,
    port: i32,
}

impl InetSocketAddress {
    /// A port of the wildcard address, 0.0.0.0.
    ///
    /// `port`: 0 for any free one. An error if it is not in 0..65535.
    pub fn new(port: i32) -> Result<InetSocketAddress, IllegalArgumentException> {
        InetSocketAddress::new_InetAddress(&InetAddress::_new([0; 4]), port)
    }

    /// An error if the port is not in 0..65535.
    pub fn new_InetAddress(address: &InetAddress, port: i32) -> Result<InetSocketAddress, IllegalArgumentException> {
        if !(0..=0xFFFF).contains(&port) {
            return Err(IllegalArgumentException::new(format!("port out of range:{port}")));
        }
        Ok(InetSocketAddress {
            address: address.clone(),
            port,
        })
    }

    /// Internal to the sockets: a port that needs no check.
    pub fn _new(address: [u8; 4], port: u16) -> InetSocketAddress {
        InetSocketAddress {
            address: InetAddress::_new(address),
            port: i32::from(port),
        }
    }

    /// The address that the system gives for a socket of IPv4.
    pub fn _fromSystem(address: SocketAddr) -> InetSocketAddress {
        InetSocketAddress {
            address: InetAddress::_fromSystem(address.ip()),
            port: i32::from(address.port()),
        }
    }

    /// The address as the system takes it.
    pub fn _toSystem(&self) -> SocketAddrV4 {
        SocketAddrV4::new((*self.address.getAddress()).into(), self.port as u16)
    }

    pub fn getAddress(&self) -> &InetAddress {
        &self.address
    }

    pub fn getPort(&self) -> i32 {
        self.port
    }

    pub fn equals(&self, other: &InetSocketAddress) -> bool {
        self.port == other.port && self.address.equals(&other.address)
    }
}

impl PartialEq for InetSocketAddress {
    fn eq(&self, other: &Self) -> bool {
        self.equals(other)
    }
}

impl Eq for InetSocketAddress {}
