use super::ffi;
use super::ffi::RustWriter;
use crate::common::error::Error;

/// OCCT's native shape-kind values. A Shape wrapper may hold any BREP level.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum ShapeKind {
    Compound,
    CompSolid,
    Solid,
    Shell,
    Face,
    Wire,
    Edge,
    Vertex,
    Other,
}

impl ShapeKind {
    fn from_occt(value: i32) -> Self {
        match value {
            0 => Self::Compound,
            1 => Self::CompSolid,
            2 => Self::Solid,
            3 => Self::Shell,
            4 => Self::Face,
            5 => Self::Wire,
            6 => Self::Edge,
            7 => Self::Vertex,
            _ => Self::Other,
        }
    }
}

/// Topological orientation stored by OCCT on a shape occurrence.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum ShapeOrientation {
    Forward,
    Reversed,
    Internal,
    External,
    Other,
}

impl ShapeOrientation {
    fn from_occt(value: i32) -> Self {
        match value {
            0 => Self::Forward,
            1 => Self::Reversed,
            2 => Self::Internal,
            3 => Self::External,
            _ => Self::Other,
        }
    }
}

/// Type-erased TopoDS_Shape handle. Unlike the typed Solid reader, this keeps
/// the BREP root kind and allows traversal through the original direct-child
/// hierarchy without flattening compounds or rebuilding shared sub-shapes.
pub struct Shape {
    pub(crate) inner: cxx::UniquePtr<ffi::TopoDS_Shape>,
}

impl Shape {
    /// Create a type-erased shallow handle to an existing Solid without copying
    /// its underlying TShape or changing its location/orientation.
    pub fn from_solid(solid: &super::solid::Solid) -> Self {
        Self { inner: ffi::shape_from_solid(&solid.inner) }
    }

    /// Create a type-erased shallow handle to an existing Shell.
    pub fn from_shell(shell: &super::shell::Shell) -> Self {
        Self { inner: ffi::shape_from_shell(&shell.inner) }
    }

    /// Create a type-erased shallow handle to an existing Face.
    pub fn from_face(face: &super::face::Face) -> Self {
        Self { inner: ffi::shape_from_face(&face.inner) }
    }

    /// Create a type-erased shallow handle to an existing Wire.
    pub fn from_wire(wire: &super::wire::Wire) -> Self {
        Self { inner: ffi::shape_from_wire(&wire.inner) }
    }

    /// Create a type-erased shallow handle to an existing Edge.
    pub fn from_edge(edge: &super::edge::Edge) -> Self {
        Self { inner: ffi::shape_from_edge(&edge.inner) }
    }

    /// Create a type-erased shallow handle to an existing Vertex.
    pub fn from_vertex(vertex: &super::vertex::Vertex) -> Self {
        Self { inner: ffi::shape_from_vertex(&vertex.inner) }
    }

    /// Read the BREP root as a generic OCCT shape, regardless of its topology kind.
    pub fn read_brep<R: std::io::Read>(reader: &mut R) -> Result<Self, Error> {
        let mut bytes = Vec::new();
        std::io::Read::read_to_end(reader, &mut bytes)?;
        let inner = ffi::read_brep_root(&bytes).map_err(|e| Error::Io(
            std::io::Error::new(std::io::ErrorKind::InvalidData, format!("brep root: {}", e.what()))
        ))?;
        Ok(Self { inner })
    }

    /// Read all transferred STEP roots without sewing open sheets into solids.
    /// Retains the native root type and shared topology. Unlike Solid::read_step,
    /// this does not apply the solid-only orphan-recovery policy.
    pub fn read_step<R: std::io::Read>(reader: &mut R, step: crate::Step) -> Result<Self, Error> {
        let mut reader = ffi::RustReader::from_ref(reader);
        let inner = ffi::read_step_root(&mut reader, step.unit as u8)
            .map_err(|e| Error::Io(std::io::Error::new(
                std::io::ErrorKind::InvalidData, format!("step root: {}", e.what())
            )))?;
        Ok(Self { inner })
    }

    /// Wrap one transferred face in an open shell without sewing or copying
    /// its existing edge/vertex topology.
    pub fn wrap_face_as_shell(face: &super::face::Face) -> Result<super::shell::Shell, Error> {
        let inner = ffi::wrap_step_face_as_shell(&face.inner)
            .map_err(|e| Error::Validation(format!("wrap face as shell: {}", e.what())))?;
        Ok(super::shell::Shell::from_inner(inner))
    }

    /// Write the exact shape hierarchy using OCCT BinTools (no triangulation).
    pub fn write_brep<W: std::io::Write>(&self, writer: &mut W) -> Result<(), Error> {
        let mut rust_writer = RustWriter::from_ref(writer);
        ffi::write_brep_shape(&self.inner, &mut rust_writer).map_err(|e| Error::Io(
            std::io::Error::other(format!("brep root write: {}", e.what()))
        ))
    }

    pub fn kind(&self) -> ShapeKind { ShapeKind::from_occt(ffi::generic_shape_kind(&self.inner)) }
    pub fn id(&self) -> u64 { ffi::generic_shape_tshape_id(&self.inner) }

    /// Orientation of this occurrence in its parent topology.
    pub fn orientation(&self) -> ShapeOrientation {
        ShapeOrientation::from_occt(ffi::generic_shape_orientation(&self.inner))
    }

    /// Cumulative placement as a column-major 4x4 affine matrix in world space.
    /// The returned matrix includes the location inherited from parent shapes.
    pub fn location(&self) -> glam::DMat4 {
        let values = ffi::generic_shape_location(&self.inner);
        if values.len() != 12 {
            return glam::DMat4::IDENTITY;
        }
        glam::DMat4::from_cols_array(&[
            values[0], values[4], values[8], 0.0,
            values[1], values[5], values[9], 0.0,
            values[2], values[6], values[10], 0.0,
            values[3], values[7], values[11], 1.0,
        ])
    }

    pub fn is_valid(&self) -> bool { ffi::generic_shape_is_valid(&self.inner) }


    /// Shallow typed view when this node is a Solid. The returned wrapper shares
    /// the original OCCT TShape; no geometry is rebuilt.
    pub fn try_as_solid(&self) -> Result<super::solid::Solid, Error> {
        let inner = ffi::shape_as_solid(&self.inner).map_err(|e| Error::Validation(e.what().into()))?;
        Ok(super::solid::Solid::new(inner, Default::default(), Default::default()))
    }

    pub fn try_as_shell(&self) -> Result<super::shell::Shell, Error> {
        let inner = ffi::shape_as_shell(&self.inner).map_err(|e| Error::Validation(e.what().into()))?;
        Ok(super::shell::Shell::from_inner(inner))
    }

    pub fn try_as_face(&self) -> Result<super::face::Face, Error> {
        let inner = ffi::shape_as_face(&self.inner).map_err(|e| Error::Validation(e.what().into()))?;
        Ok(super::face::Face::new(inner))
    }

    pub fn try_as_wire(&self) -> Result<super::wire::Wire, Error> {
        let inner = ffi::shape_as_wire(&self.inner).map_err(|e| Error::Validation(e.what().into()))?;
        Ok(super::wire::Wire::from_inner(inner))
    }

    pub fn try_as_edge(&self) -> Result<super::edge::Edge, Error> {
        let inner = ffi::shape_as_edge(&self.inner).map_err(|e| Error::Validation(e.what().into()))?;
        Ok(super::edge::Edge { inner })
    }

    pub fn try_as_vertex(&self) -> Result<super::vertex::Vertex, Error> {
        let inner = ffi::shape_as_vertex(&self.inner).map_err(|e| Error::Validation(e.what().into()))?;
        Ok(super::vertex::Vertex { inner })
    }

    /// Direct children only. Repeated calls return fresh shallow handles sharing
    /// the original OCCT TShapes; recurse explicitly to preserve tree boundaries.
    pub fn children(&self) -> Vec<Self> {
        ffi::shape_children(&self.inner).iter()
            .map(|child| Self { inner: ffi::clone_shape_handle(child) }).collect()
    }
}

impl Clone for Shape {
    fn clone(&self) -> Self {
        Self { inner: ffi::clone_shape_handle(&self.inner) }
    }
}

impl std::fmt::Debug for Shape {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "Shape({:?}, id={}, valid={})", self.kind(), self.id(), self.is_valid())
    }
}
