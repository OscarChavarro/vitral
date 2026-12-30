/// Emulation of `java.io.ObjectStreamConstants`: the constants of the protocol of the
/// object streams.
pub struct ObjectStreamConstants;

impl ObjectStreamConstants {
    pub const STREAM_MAGIC: i32 = 0xACED;
    pub const STREAM_VERSION: i32 = 5;
    pub const TC_BASE: i32 = 0x70;
    pub const TC_NULL: i32 = 0x70;
    pub const TC_REFERENCE: i32 = 0x71;
    pub const TC_CLASSDESC: i32 = 0x72;
    pub const TC_OBJECT: i32 = 0x73;
    pub const TC_STRING: i32 = 0x74;
    pub const TC_ARRAY: i32 = 0x75;
    pub const TC_CLASS: i32 = 0x76;
    pub const TC_BLOCKDATA: i32 = 0x77;
    pub const TC_ENDBLOCKDATA: i32 = 0x78;
    pub const TC_RESET: i32 = 0x79;
    pub const TC_BLOCKDATALONG: i32 = 0x7A;
    pub const TC_EXCEPTION: i32 = 0x7B;
    pub const TC_LONGSTRING: i32 = 0x7C;
    pub const TC_PROXYCLASSDESC: i32 = 0x7D;
    pub const TC_ENUM: i32 = 0x7E;
    pub const TC_MAX: i32 = 0x7E;
    pub const baseWireHandle: i32 = 0x7E0000;
}
