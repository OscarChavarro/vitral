//! Package `java.io`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "BufferedInputStream.rs"]
mod BufferedInputStream_module;
#[path = "BufferedOutputStream.rs"]
mod BufferedOutputStream_module;
#[path = "BufferedReader.rs"]
mod BufferedReader_module;
#[path = "ByteArrayInputStream.rs"]
mod ByteArrayInputStream_module;
#[path = "ByteArrayOutputStream.rs"]
mod ByteArrayOutputStream_module;
#[path = "Closeable.rs"]
mod Closeable_module;
#[path = "DataInputStream.rs"]
mod DataInputStream_module;
#[path = "DataInput.rs"]
mod DataInput_module;
#[path = "DataOutputStream.rs"]
mod DataOutputStream_module;
#[path = "DataOutput.rs"]
mod DataOutput_module;
#[path = "EOFException.rs"]
mod EOFException_module;
#[path = "FileDescriptor.rs"]
mod FileDescriptor_module;
#[path = "FileInputStream.rs"]
mod FileInputStream_module;
#[path = "FileNotFoundException.rs"]
mod FileNotFoundException_module;
#[path = "FileOutputStream.rs"]
mod FileOutputStream_module;
#[path = "FileReader.rs"]
mod FileReader_module;
#[path = "File.rs"]
mod File_module;
#[path = "Flushable.rs"]
mod Flushable_module;
#[path = "IOException.rs"]
mod IOException_module;
#[path = "InputStreamReader.rs"]
mod InputStreamReader_module;
#[path = "InputStream.rs"]
mod InputStream_module;
#[path = "InterruptedIOException.rs"]
mod InterruptedIOException_module;
#[path = "NotSerializableException.rs"]
mod NotSerializableException_module;
#[path = "ObjectInputStream.rs"]
mod ObjectInputStream_module;
#[path = "ObjectInput.rs"]
mod ObjectInput_module;
#[path = "ObjectOutputStream.rs"]
mod ObjectOutputStream_module;
#[path = "ObjectOutput.rs"]
mod ObjectOutput_module;
#[path = "ObjectStreamConstants.rs"]
mod ObjectStreamConstants_module;
#[path = "ObjectStreamException.rs"]
mod ObjectStreamException_module;
#[path = "OptionalDataException.rs"]
mod OptionalDataException_module;
#[path = "OutputStream.rs"]
mod OutputStream_module;
#[path = "PrintStream.rs"]
mod PrintStream_module;
#[path = "PrintWriter.rs"]
mod PrintWriter_module;
#[path = "PushbackInputStream.rs"]
mod PushbackInputStream_module;
#[path = "RandomAccessFile.rs"]
mod RandomAccessFile_module;
#[path = "Reader.rs"]
mod Reader_module;
#[path = "Serial.rs"]
mod Serial_module;
#[path = "Serializable.rs"]
mod Serializable_module;
#[path = "StreamCorruptedException.rs"]
mod StreamCorruptedException_module;
#[path = "StreamTokenizer.rs"]
mod StreamTokenizer_module;
#[path = "StringReader.rs"]
mod StringReader_module;
#[path = "UTFDataFormatException.rs"]
mod UTFDataFormatException_module;
#[path = "WriteAbortedException.rs"]
mod WriteAbortedException_module;
#[path = "_BlockDataInputStream.rs"]
mod _BlockDataInputStream_module;
#[path = "_BlockDataOutputStream.rs"]
mod _BlockDataOutputStream_module;
#[path = "_CFile.rs"]
mod _CFile_module;
#[path = "_FileOpener.rs"]
mod _FileOpener_module;
#[path = "_ModifiedUtf8.rs"]
mod _ModifiedUtf8_module;

pub use _BlockDataInputStream_module::*;
pub use _BlockDataOutputStream_module::*;
pub use _CFile_module::*;
pub use _FileOpener_module::*;
pub use _ModifiedUtf8_module::*;
pub use BufferedInputStream_module::*;
pub use BufferedOutputStream_module::*;
pub use BufferedReader_module::*;
pub use ByteArrayInputStream_module::*;
pub use ByteArrayOutputStream_module::*;
pub use Closeable_module::*;
pub use DataInput_module::*;
pub use DataInputStream_module::*;
pub use DataOutput_module::*;
pub use DataOutputStream_module::*;
pub use EOFException_module::*;
pub use File_module::*;
pub use FileDescriptor_module::*;
pub use FileInputStream_module::*;
pub use FileNotFoundException_module::*;
pub use FileOutputStream_module::*;
pub use FileReader_module::*;
pub use Flushable_module::*;
pub use IOException_module::*;
pub use InputStream_module::*;
pub use InputStreamReader_module::*;
pub use InterruptedIOException_module::*;
pub use NotSerializableException_module::*;
pub use ObjectInput_module::*;
pub use ObjectInputStream_module::*;
pub use ObjectOutput_module::*;
pub use ObjectOutputStream_module::*;
pub use ObjectStreamConstants_module::*;
pub use ObjectStreamException_module::*;
pub use OptionalDataException_module::*;
pub use OutputStream_module::*;
pub use PrintStream_module::*;
pub use PrintWriter_module::*;
pub use PushbackInputStream_module::*;
pub use RandomAccessFile_module::*;
pub use Reader_module::*;
pub use Serial_module::*;
pub use Serializable_module::*;
pub use StreamCorruptedException_module::*;
pub use StreamTokenizer_module::*;
pub use StringReader_module::*;
pub use UTFDataFormatException_module::*;
pub use WriteAbortedException_module::*;
