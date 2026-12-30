use crate::java::lang::IllegalArgumentException;
use crate::java::net::InetAddress;

/// Emulation of `java.net.DatagramPacket`: the data of a datagram that is sent or
/// received with a `DatagramSocket`, and the host and port at the other end.
///
/// As in Java, the packet refers to the buffer it is given: it does not copy nor own it.
///
/// Deviation from Java: the methods are not synchronized.
///
/// Rust port note: the length of the buffer is known, so, as in Java, the ranges that are
/// not in it are rejected. While the packet lives, its buffer is reached with `getData`
/// and `getData_mut`.
pub struct DatagramPacket<'a> {
    bufferRef: &'a mut [u8],
    offset: i32,
    /// Length of the data, and the most that a reception may store.
    length: i32,
    bufferLength: i32,
    /// `None` while the address is null in Java.
    address: Option<InetAddress>,
    port: i32,
}

/// Whether `length` bytes from `offset` are in the buffer.
fn isInBuffer(buffer: &[u8], offset: i32, length: i32) -> bool {
    offset >= 0 && length >= 0 && offset as usize + length as usize <= buffer.len()
}

impl<'a> DatagramPacket<'a> {
    /// A packet to receive datagrams of up to `length` bytes. An error if they are not in
    /// the buffer.
    pub fn new(buffer: &'a mut [u8], length: i32) -> Result<DatagramPacket<'a>, IllegalArgumentException> {
        DatagramPacket::new_int(buffer, 0, length)
    }

    pub fn new_int(
        buffer: &'a mut [u8],
        offset: i32,
        length: i32,
    ) -> Result<DatagramPacket<'a>, IllegalArgumentException> {
        let mut packet = DatagramPacket {
            bufferRef: &mut [],
            offset: 0,
            length: 0,
            bufferLength: 0,
            address: None,
            port: 0,
        };
        packet.setData(buffer, offset, length)?;
        Ok(packet)
    }

    /// A packet to send `length` bytes to a port of a host. An error if they are not in
    /// the buffer, or the port is not in 0..65535.
    pub fn new_InetAddress_int(
        buffer: &'a mut [u8],
        length: i32,
        address: &InetAddress,
        port: i32,
    ) -> Result<DatagramPacket<'a>, IllegalArgumentException> {
        DatagramPacket::new_int_InetAddress_int(buffer, 0, length, address, port)
    }

    pub fn new_int_InetAddress_int(
        buffer: &'a mut [u8],
        offset: i32,
        length: i32,
        address: &InetAddress,
        port: i32,
    ) -> Result<DatagramPacket<'a>, IllegalArgumentException> {
        let mut packet = DatagramPacket::new_int(buffer, offset, length)?;
        packet.setAddress(address);
        packet.setPort(port)?;
        Ok(packet)
    }

    /// The host that sent the received datagram, or the destination; `None` if there is
    /// none.
    pub fn getAddress(&self) -> Option<&InetAddress> {
        self.address.as_ref()
    }

    pub fn getPort(&self) -> i32 {
        self.port
    }

    /// The whole buffer.
    pub fn getData(&self) -> &[u8] {
        self.bufferRef
    }

    pub fn getData_mut(&mut self) -> &mut [u8] {
        self.bufferRef
    }

    pub fn getOffset(&self) -> i32 {
        self.offset
    }

    /// The length of the received data, or of the data to send.
    pub fn getLength(&self) -> i32 {
        self.length
    }

    pub fn setAddress(&mut self, address: &InetAddress) {
        self.address = Some(address.clone());
    }

    pub fn setPort(&mut self, port: i32) -> Result<(), IllegalArgumentException> {
        if !(0..=0xFFFF).contains(&port) {
            return Err(IllegalArgumentException::new(format!("Port out of range:{port}")));
        }
        self.port = port;
        Ok(())
    }

    pub fn setData(&mut self, buffer: &'a mut [u8], offset: i32, length: i32) -> Result<(), IllegalArgumentException> {
        if !isInBuffer(buffer, offset, length) {
            return Err(IllegalArgumentException::new("illegal length or offset"));
        }
        self.bufferRef = buffer;
        self.offset = offset;
        self.length = length;
        self.bufferLength = length;
        Ok(())
    }

    pub fn setLength(&mut self, length: i32) -> Result<(), IllegalArgumentException> {
        if !isInBuffer(self.bufferRef, self.offset, length) {
            return Err(IllegalArgumentException::new("illegal length"));
        }
        self.length = length;
        self.bufferLength = length;
        Ok(())
    }

    /// Internal to `DatagramSocket` (package-private in the JDK): the data to send.
    pub fn _getPayload(&self) -> &[u8] {
        &self.bufferRef[self.offset as usize..][..self.length as usize]
    }

    /// Internal to `DatagramSocket`: where a reception stores the data, with room for the
    /// most that it may store.
    pub fn _getRoom(&mut self) -> &mut [u8] {
        &mut self.bufferRef[self.offset as usize..][..self.bufferLength as usize]
    }

    /// Internal to `DatagramSocket`: the result of a reception, that does not change the
    /// most that the next one may store.
    pub fn _setReceived(&mut self, length: i32, address: InetAddress, port: i32) {
        self.length = length;
        self.address = Some(address);
        self.port = port;
    }
}
