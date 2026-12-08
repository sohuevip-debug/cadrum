use super::{edge::Edge, ffi};
use crate::common::error::Error;
use std::sync::OnceLock;

/// Exact OCCT wire topology. Edge access is lazy and preserves the original
/// shared edge TShapes rather than rebuilding a polygon approximation.
pub struct Wire {
    pub(crate) inner: cxx::UniquePtr<ffi::TopoDS_Wire>,
    edges: OnceLock<Vec<Edge>>,
}

impl Wire {
    pub(crate) fn from_inner(inner: cxx::UniquePtr<ffi::TopoDS_Wire>) -> Self {
        Self { inner, edges: OnceLock::new() }
    }

    pub fn read_brep<R: std::io::Read>(reader: &mut R) -> Result<Vec<Self>, Error> {
        let mut bytes = Vec::new();
        std::io::Read::read_to_end(reader, &mut bytes)?;
        let raw = ffi::read_brep_wire_stream(&bytes).map_err(|e| Error::Io(
            std::io::Error::new(std::io::ErrorKind::InvalidData, format!("brep wires: {}", e.what()))
        ))?;
        Ok(raw.iter().map(|wire| Self {
            inner: ffi::clone_wire_handle(wire),
            edges: OnceLock::new(),
        }).collect())
    }

    pub fn id(&self) -> u64 { ffi::wire_tshape_id(&self.inner) }
    pub fn is_valid(&self) -> bool { ffi::wire_is_valid(&self.inner) }
    pub fn iter_edge(&self) -> impl Iterator<Item = &Edge> + '_ {
        self.edges.get_or_init(|| ffi::wire_edges(&self.inner).iter()
            .map(|edge| Edge { inner: ffi::clone_edge_handle(edge) }).collect()).iter()
    }
}

impl Clone for Wire {
    fn clone(&self) -> Self {
        Self { inner: ffi::clone_wire_handle(&self.inner), edges: OnceLock::new() }
    }
}

impl std::fmt::Debug for Wire {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "Wire({}, edges={}, valid={})", self.id(), self.iter_edge().count(), self.is_valid())
    }
}
