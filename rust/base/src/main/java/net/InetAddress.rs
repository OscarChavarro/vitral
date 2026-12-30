use std::net::{IpAddr, Ipv4Addr, ToSocketAddrs};

use crate::java::lang::{Object, String, ThrowableType};
use crate::java::net::UnknownHostException;

/// Emulation of `java.net.InetAddress`: the IP address of a host. As `String`, it is
/// immutable and it is used by value.
///
/// Deviation from Java: only IPv4 addresses (`java.net.Inet4Address`), and what the name
/// service answers is not kept: `getLocalHost` asks every time, and `getHostName` too
/// when the address was not made with a name.
///
/// Rust port note: the standard library only asks the name service for the addresses of a
/// name. So `getHostName` looks for the name of an address in `/etc/hosts`; the names that
/// only a server knows (DNS, mDNS, NIS) are not found, and give the address as text. The
/// name of this machine is read from `/proc/sys/kernel/hostname`; in a system without
/// it, `getLocalHost` gives the loopback address.
#[derive(Clone, Debug)]
pub struct InetAddress {
    /// In network byte order.
    address: [u8; 4],
    /// The name that the address was made with; empty if there was none.
    hostName: String,
}

const HOSTS_FILE: &str = "/etc/hosts";
const HOST_NAME_FILE: &str = "/proc/sys/kernel/hostname";

/// The IPv4 address that the system gives for one of its tables, or `None`. The loopback
/// address of IPv6 is also the one of IPv4.
fn toIpv4(address: IpAddr) -> Option<Ipv4Addr> {
    match address {
        IpAddr::V4(address) => Some(address),
        IpAddr::V6(address) if address.is_loopback() => Some(Ipv4Addr::LOCALHOST),
        IpAddr::V6(address) => address.to_ipv4_mapped(),
    }
}

/// The IPv4 addresses of a host, one at least, or an exception.
fn findAddresses(host: &String) -> Result<Vec<[u8; 4]>, UnknownHostException> {
    let unknown = |reason: &str| UnknownHostException::new(host.concat(": ") + reason);
    let Ok(name) = std::str::from_utf8(host.c_str()) else {
        return Err(unknown("Name or service not known"));
    };
    // A name can not have it: it is an address of IPv6
    let isNumeric6 = name.contains(':');
    let found = (name, 0)
        .to_socket_addrs()
        .map_err(|error| match error.raw_os_error() {
            Some(_) => unknown("System error"),
            // After the text of the library there is the one of the system
            None => {
                let text = error.to_string();
                unknown(text.split_once(": ").map_or(text.as_str(), |(_, reason)| reason))
            }
        })?;
    let addresses: Vec<[u8; 4]> = found
        .filter(|entry| !(isNumeric6 && entry.ip().is_loopback()))
        .filter_map(|entry| Some(toIpv4(entry.ip())?.octets()))
        .collect();
    if !addresses.is_empty() {
        Ok(addresses)
    } else if isNumeric6 {
        Err(unknown("Address family for hostname not supported"))
    } else {
        Err(unknown("No address associated with hostname"))
    }
}

/// True for an address in numbers ("127.0.0.1"), that is not a name.
fn isNumeric(host: &String) -> bool {
    host.c_str().iter().all(|&c| c == b'.' || c.is_ascii_digit())
}

/// The first name of an address in the text of `/etc/hosts`: lines with an address and
/// its names, and comments after `#`.
fn findInHosts(hosts: &str, address: [u8; 4]) -> Option<&str> {
    hosts.lines().find_map(|line| {
        let mut words = line.split('#').next()?.split_ascii_whitespace();
        let entry = toIpv4(words.next()?.parse().ok()?)?;
        let name = words.next()?;
        (entry.octets() == address).then_some(name)
    })
}

impl InetAddress {
    /// An address without a name.
    pub fn _new(address: [u8; 4]) -> InetAddress {
        InetAddress {
            address,
            hostName: String::new(),
        }
    }

    /// The address that the system gives for a socket of IPv4.
    pub fn _fromSystem(address: IpAddr) -> InetAddress {
        InetAddress::_new(toIpv4(address).unwrap_or(Ipv4Addr::UNSPECIFIED).octets())
    }

    /// `address`: its 4 bytes, in network byte order. An error if there is another
    /// number of them.
    pub fn getByAddress(address: &[u8]) -> Result<InetAddress, UnknownHostException> {
        match address.try_into() {
            Ok(bytes) => Ok(InetAddress::_new(bytes)),
            Err(_) => Err(UnknownHostException::new("addr is of illegal length")),
        }
    }

    /// The first address of a host, or an exception if it has none.
    ///
    /// `host`: name of a host, or its address ("127.0.0.1"); as in Java, an empty one is
    /// the loopback address.
    pub fn getByName(host: impl AsRef<[u8]>) -> Result<InetAddress, UnknownHostException> {
        let host = String::from(host.as_ref());
        if host.isEmpty() {
            return Ok(InetAddress::getLoopbackAddress());
        }
        Ok(InetAddress {
            address: findAddresses(&host)?[0],
            hostName: if isNumeric(&host) { String::new() } else { host },
        })
    }

    /// The address of this machine: the one of its name in the system, or an exception
    /// if that name has none.
    pub fn getLocalHost() -> Result<InetAddress, UnknownHostException> {
        let Ok(name) = std::fs::read(HOST_NAME_FILE) else {
            return Ok(InetAddress::getLoopbackAddress());
        };
        let local = String::from(name.trim_ascii_end());
        if local.equals("localhost") {
            return Ok(InetAddress::getLoopbackAddress());
        }
        match findAddresses(&local) {
            Ok(addresses) => Ok(InetAddress {
                address: addresses[0],
                hostName: local,
            }),
            Err(problem) => Err(UnknownHostException::new(local + ": " + problem.getMessage())),
        }
    }

    /// localhost, 127.0.0.1.
    pub fn getLoopbackAddress() -> InetAddress {
        InetAddress {
            address: Ipv4Addr::LOCALHOST.octets(),
            hostName: String::from("localhost"),
        }
    }

    /// The bytes of the address, in network byte order. They belong to this object (Java
    /// gives a copy).
    pub fn getAddress(&self) -> &[u8; 4] {
        &self.address
    }

    /// The name that this address was made with (`getByName`, `getLocalHost`,
    /// `getLoopbackAddress`). Without one, the system is asked for it; if it does not
    /// know, or the name it gives does not have this address, the address as text.
    pub fn getHostName(&self) -> String {
        if self.hostName.isEmpty() {
            self.findHostName()
        } else {
            self.hostName.clone()
        }
    }

    fn findHostName(&self) -> String {
        let hosts = std::fs::read(HOSTS_FILE).unwrap_or_default();
        let hosts = std::string::String::from_utf8_lossy(&hosts);
        let Some(name) = findInHosts(&hosts, self.address).map(String::from) else {
            return self.getHostAddress();
        };
        // As Java: who manages the names of an address may give the name of the host of
        // another one, so the name has to have this address
        match findAddresses(&name) {
            Ok(addresses) if addresses.contains(&self.address) => name,
            _ => self.getHostAddress(),
        }
    }

    /// The address as text, "127.0.0.1".
    pub fn getHostAddress(&self) -> String {
        String::from(Ipv4Addr::from(self.address).to_string())
    }

    /// True for 0.0.0.0.
    pub fn isAnyLocalAddress(&self) -> bool {
        self.hashCode() == 0
    }

    /// True for 127.x.x.x.
    pub fn isLoopbackAddress(&self) -> bool {
        self.address[0] == 127
    }

    /// True for an address of a private network (RFC 1918): 10.x.x.x, 172.16.x.x to
    /// 172.31.x.x and 192.168.x.x.
    pub fn isSiteLocalAddress(&self) -> bool {
        let [first, second, ..] = self.address;
        first == 10 || (first == 172 && (second & 0xF0) == 16) || (first == 192 && second == 168)
    }

    pub fn equals(&self, other: &InetAddress) -> bool {
        self.hashCode() == other.hashCode()
    }

    /// The address as an integer, as `java.net.Inet4Address`.
    pub fn hashCode(&self) -> i32 {
        i32::from_be_bytes(self.address)
    }
}

impl Object for InetAddress {
    fn equals(&self, other: &Self) -> bool {
        InetAddress::equals(self, other)
    }

    fn hashCode(&self) -> i32 {
        InetAddress::hashCode(self)
    }
}

impl PartialEq for InetAddress {
    fn eq(&self, other: &Self) -> bool {
        self.equals(other)
    }
}

impl Eq for InetAddress {}
