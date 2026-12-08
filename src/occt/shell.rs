use super::{face::Face, ffi};
use super::ffi::RustWriter;
use crate::common::error::Error;

/// A sewn OCCT shell. Unlike Solid, a shell may be open and has no volume.
pub struct Shell {
    pub(crate) inner: cxx::UniquePtr<ffi::TopoDS_Shell>,
    faces: std::sync::OnceLock<Vec<Face>>,
}

impl Shell {
    pub(crate) fn from_inner(inner: cxx::UniquePtr<ffi::TopoDS_Shell>) -> Self {
        Self { inner, faces: std::sync::OnceLock::new() }
    }

    /// Write shells as a BinTools BREP compound. Topology is exact; no tessellation is serialized.
    pub fn write_brep<'a, W: std::io::Write>(
        shells: impl IntoIterator<Item = &'a Self>,
        writer: &mut W,
    ) -> Result<(), Error> {
        let shells: Vec<&Shell> = shells.into_iter().collect();
        if shells.is_empty() {
            return Err(Error::Validation("cannot write an empty shell collection".into()));
        }
        let mut raw = ffi::shell_vec_new();
        for shell in &shells {
            ffi::shell_vec_push(raw.pin_mut(), &shell.inner);
        }
        let mut rust_writer = RustWriter::from_ref(writer);
        ffi::write_brep_shell_stream(&raw, &mut rust_writer).map_err(|e| Error::Io(
            std::io::Error::other(format!("brep shells: {}", e.what()))
        ))
    }

    /// Read all shell sub-shapes from a BinTools BREP payload, retaining open
    /// shells instead of silently dropping them as the legacy solid-only reader does.
    pub fn read_brep<R: std::io::Read>(reader: &mut R) -> Result<Vec<Self>, Error> {
        let mut bytes = Vec::new();
        std::io::Read::read_to_end(reader, &mut bytes)?;
        let raw = ffi::read_brep_shell_stream(&bytes).map_err(|e| Error::Io(
            std::io::Error::new(std::io::ErrorKind::InvalidData, format!("brep shells: {}", e.what()))
        ))?;
        Ok(raw.iter().map(|shell| Self {
            inner: ffi::clone_shell_handle(shell),
            faces: std::sync::OnceLock::new(),
        }).collect())
    }

    /// Sew connected faces into one shell, preserving shared OCCT topology.
    /// Open boundaries are allowed; disconnected shells and stray faces are not.
    pub fn sew<'a>(faces: impl IntoIterator<Item = &'a Face>, tolerance: f64) -> Result<Self, Error> {
        if !tolerance.is_finite() || tolerance <= 0.0 {
            return Err(Error::Validation("shell sewing tolerance must be positive and finite".into()));
        }
        let mut vec = ffi::face_vec_new();
        let mut count = 0usize;
        for face in faces {
            ffi::face_vec_push(vec.pin_mut(), &face.inner);
            count += 1;
        }
        if count == 0 {
            return Err(Error::Validation("cannot sew an empty face collection".into()));
        }
        let inner = ffi::make_sewn_shell(&vec, tolerance)
            .map_err(|e| Error::Validation(format!("shell sewing: {}", e.what())))?;
        Ok(Self { inner, faces: std::sync::OnceLock::new() })
    }

    /// Stable for the lifetime of this in-memory OCCT shape; not a persistent file identifier.
    pub fn id(&self) -> u64 { ffi::shell_tshape_id(&self.inner) }

    pub fn is_valid(&self) -> bool { ffi::shell_is_valid(&self.inner) }

    pub fn iter_face(&self) -> impl Iterator<Item = &Face> + '_ {
        self.faces.get_or_init(|| ffi::shell_faces(&self.inner).iter()
            .map(|f| Face::new(ffi::clone_face_handle(f))).collect()).iter()
    }
}

impl Clone for Shell {
    fn clone(&self) -> Self {
        Self { inner: ffi::clone_shell_handle(&self.inner), faces: std::sync::OnceLock::new() }
    }
}

impl std::fmt::Debug for Shell {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "Shell({}, faces={}, valid={})", self.id(), self.iter_face().count(), self.is_valid())
    }
}
