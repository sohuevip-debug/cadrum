use super::ffi;
use crate::common::error::Error;
use glam::DVec3;

/// An exact OCCT vertex, retaining its TShape identity and world-space point.
pub struct Vertex {
    pub(crate) inner: cxx::UniquePtr<ffi::TopoDS_Vertex>,
}

impl Vertex {
    /// Extract unique topological vertices from a BinTools BREP shape.
    pub fn read_brep<R: std::io::Read>(reader: &mut R) -> Result<Vec<Self>, Error> {
        let mut bytes = Vec::new();
        std::io::Read::read_to_end(reader, &mut bytes)?;
        let raw = ffi::read_brep_vertex_stream(&bytes).map_err(|e| Error::Io(
            std::io::Error::new(std::io::ErrorKind::InvalidData, format!("brep vertices: {}", e.what()))
        ))?;
        Ok(raw.iter().map(|v| Self { inner: ffi::clone_vertex_handle(v) }).collect())
    }

    pub fn id(&self) -> u64 { ffi::vertex_tshape_id(&self.inner) }

    pub fn point(&self) -> DVec3 {
        let (mut x, mut y, mut z) = (0.0, 0.0, 0.0);
        ffi::vertex_point(&self.inner, &mut x, &mut y, &mut z);
        DVec3::new(x, y, z)
    }

    /// Geometric tolerance stored on this vertex, in model units.
    pub fn tolerance(&self) -> f64 {
        ffi::vertex_tolerance(&self.inner)
    }

    /// Parameter of this vertex on an incident edge, when OCCT has one stored.
    /// Returns `None` when the vertex is not associated with that edge.
    pub fn parameter_on_edge(&self, edge: &super::edge::Edge) -> Option<f64> {
        let mut parameter = 0.0;
        ffi::vertex_parameter_on_edge(&self.inner, &edge.inner, &mut parameter)
            .then_some(parameter)
    }
}

impl Clone for Vertex {
    fn clone(&self) -> Self {
        Self { inner: ffi::clone_vertex_handle(&self.inner) }
    }
}

impl std::fmt::Debug for Vertex {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "Vertex({}, point={:?})", self.id(), self.point())
    }
}
