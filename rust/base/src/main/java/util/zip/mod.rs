//! Package `java.util.zip`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "CRC32.rs"]
mod CRC32_module;
#[path = "Checksum.rs"]
mod Checksum_module;
#[path = "DataFormatException.rs"]
mod DataFormatException_module;
#[path = "GZIPInputStream.rs"]
mod GZIPInputStream_module;
#[path = "InflaterInputStream.rs"]
mod InflaterInputStream_module;
#[path = "Inflater.rs"]
mod Inflater_module;
#[path = "ZipException.rs"]
mod ZipException_module;
#[path = "_HuffmanTable.rs"]
mod _HuffmanTable_module;
#[path = "_InflateDecoder.rs"]
mod _InflateDecoder_module;
#[path = "_rangeOf.rs"]
mod _rangeOf_module;

pub use _HuffmanTable_module::*;
pub use _InflateDecoder_module::*;
pub use _rangeOf_module::*;
pub use CRC32_module::*;
pub use Checksum_module::*;
pub use DataFormatException_module::*;
pub use GZIPInputStream_module::*;
pub use Inflater_module::*;
pub use InflaterInputStream_module::*;
pub use ZipException_module::*;
