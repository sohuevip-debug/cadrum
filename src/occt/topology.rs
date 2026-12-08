use crate::common::error::Error;
use glam::DVec3;

/// Read the unique exact BREP vertices as world-space points.
pub fn read_brep_vertices<R: std::io::Read>(reader: &mut R) -> Result<Vec<DVec3>, Error> {
    Ok(crate::occt::vertex::Vertex::read_brep(reader)?
        .into_iter().map(|vertex| vertex.point()).collect())
}
