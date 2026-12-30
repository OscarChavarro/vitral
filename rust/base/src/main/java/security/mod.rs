//! Package `java.security`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "DigestException.rs"]
mod DigestException_module;
#[path = "GeneralSecurityException.rs"]
mod GeneralSecurityException_module;
#[path = "MessageDigest.rs"]
mod MessageDigest_module;
#[path = "NoSuchAlgorithmException.rs"]
mod NoSuchAlgorithmException_module;
#[path = "SecureRandom.rs"]
mod SecureRandom_module;
#[path = "_Sha1MessageDigest.rs"]
mod _Sha1MessageDigest_module;

pub use _Sha1MessageDigest_module::*;
pub use DigestException_module::*;
pub use GeneralSecurityException_module::*;
pub use MessageDigest_module::*;
pub use NoSuchAlgorithmException_module::*;
pub use SecureRandom_module::*;
