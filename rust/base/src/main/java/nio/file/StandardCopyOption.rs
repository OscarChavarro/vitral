/// Port of the part of `java.nio.file.StandardCopyOption` used by VITRAL.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum StandardCopyOption {
    /// Replaces the target file if it exists.
    REPLACE_EXISTING,
}
