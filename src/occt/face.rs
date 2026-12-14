use super::edge::{wires_from_edges, Edge};
use super::ffi;
use crate::common::error::Error;
use crate::common::surface::{Surface, SurfaceKind};
use crate::traits::FaceStruct;
use glam::DVec3;
use std::sync::OnceLock;

/// A face topology shape.
///
/// `edges` is a lazy `OnceLock` cache populated on first `iter_edge` call,
/// matching the pattern used by `Solid`. Faces yielded from `Solid::iter_face`
/// are constructed fresh each time the parent solid's face cache is built, so
/// the OnceLock matches the lifetime of the enclosing `Vec<Face>`.
pub struct Face {
	pub(crate) inner: cxx::UniquePtr<ffi::TopoDS_Face>,
	edges: OnceLock<Vec<Edge>>,
}

impl Face {
    /// Return a face handle with opposite topological orientation while sharing its OCCT TShape.
    pub fn reversed(&self) -> Self {
        Face::new(ffi::reverse_face(&self.inner))
    }

    /// Sample every p-curve representation of an edge on this face.
    /// Seam edges can return two curves; UV samples are ordered by increasing parameter.
    pub fn pcurves_for_edge(&self, edge: &Edge, samples_per_curve: usize) -> Result<Vec<super::nurbs::PCurveData>, Error> {
        if !(2..=65536).contains(&samples_per_curve) {
            return Err(Error::Validation("pcurve sampling requires 2..=65536 samples".into()));
        }
        if !self.iter_edge().any(|candidate| ffi::edge_is_same(&candidate.inner, &edge.inner)) {
            return Err(Error::Validation("pcurve query edge is not incident to this face".into()));
        }
        Ok(ffi::face_edge_pcurves(&self.inner, &edge.inner, samples_per_curve as u32)
            .into_iter().map(super::nurbs::PCurveData::from).collect())
    }

    /// Read the exact tensor-product NURBS basis underlying this face, if present.
    /// Trimming remains available through the face's original wire/edge topology.
    pub fn nurbs_surface_data(&self) -> Option<super::nurbs::NurbsSurfaceData> {
        let raw = ffi::face_nurbs_surface_data(&self.inner);
        raw.found.then(|| super::nurbs::NurbsSurfaceData::from(raw))
    }

    /// Extract unique exact faces from a BinTools BREP shape.
    pub fn read_brep<R: std::io::Read>(reader: &mut R) -> Result<Vec<Self>, Error> {
        let mut bytes = Vec::new();
        std::io::Read::read_to_end(reader, &mut bytes)?;
        let raw = ffi::read_brep_face_stream(&bytes).map_err(|e| Error::Io(
            std::io::Error::new(std::io::ErrorKind::InvalidData, format!("brep faces: {}", e.what()))
        ))?;
        Ok(raw.iter().map(|f| Self::new(ffi::clone_face_handle(f))).collect())
    }

    /// Construct a trimmed face on an exact tensor-product NURBS surface.
    /// Control points and optional weights are row-major (U first, then V).
    /// Boundary curves remain exact 3D edges; OCCT generates their p-curves and seams.
    pub fn nurbs_surface(
        control_points: &[DVec3], weights: &[f64], nu: u32, nv: u32,
        u_knots: &[f64], u_multiplicities: &[i32],
        v_knots: &[f64], v_multiplicities: &[i32],
        u_degree: u32, v_degree: u32, u_periodic: bool, v_periodic: bool,
        boundary: &[Edge],
    ) -> Result<Self, Error> {
        let invalid = |s: &str| Error::Validation(format!("nurbs face: {s}"));
        if nu < 2 || nv < 2 || u_degree == 0 || v_degree == 0 || u_degree >= nu || v_degree >= nv {
            return Err(invalid("invalid pole dimensions or degrees"));
        }
        let count = nu as usize * nv as usize;
        if control_points.len() != count || (!weights.is_empty() && weights.len() != count) {
            return Err(invalid("control point and weight arrays must match nu*nv"));
        }
        if control_points.iter().any(|p| !p.is_finite()) || weights.iter().any(|w| !w.is_finite() || *w <= 0.0) {
            return Err(invalid("poles must be finite and weights positive"));
        }
        let basis_ok = |k: &[f64], m: &[i32], n: u32, degree: u32, periodic: bool| {
            if k.len() < 2 || k.len() != m.len() || k.iter().any(|v| !v.is_finite())
                || k.windows(2).any(|w| w[1] <= w[0]) || m.iter().any(|v| *v < 1 || *v > degree as i32 + 1) { return false; }
            m.iter().map(|v| *v as usize).sum::<usize>() == n as usize + degree as usize + if periodic { 0 } else { 1 }
        };
        if !basis_ok(u_knots, u_multiplicities, nu, u_degree, u_periodic)
            || !basis_ok(v_knots, v_multiplicities, nv, v_degree, v_periodic) {
            return Err(invalid("invalid U/V knot vectors or multiplicity sums"));
        }
        let poles: Vec<f64> = control_points.iter().flat_map(|p| [p.x,p.y,p.z]).collect();
        let wires = super::edge::wires_from_edges(boundary).map_err(|e| invalid(&e.what()))?;
        let inner = ffi::make_nurbs_face(&poles, weights, nu, nv, u_knots, u_multiplicities,
            v_knots, v_multiplicities, u_degree, v_degree, u_periodic, v_periodic, &wires)
            .map_err(|e| invalid(&e.what()))?;
        Ok(Face::new(inner))
    }

	// Create a Face wrapping a `TopoDS_Face`.
	pub(crate) fn new(inner: cxx::UniquePtr<ffi::TopoDS_Face>) -> Self {
		Face { inner, edges: OnceLock::new() }
	}
}

impl std::fmt::Debug for Face {
	fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
		write!(f, "Face({})", self.id())
	}
}

impl FaceStruct for Face {
	type Edge = Edge;

	fn face<'a>(surface: &Surface, profile: impl IntoIterator<Item = &'a Edge>) -> Result<Self, Error> {
		let wires = wires_from_edges(profile).map_err(|e| Error::Validation(format!("face: {}", e.what())))?;
		let (kind, p1, p2) = match surface.kind {
			SurfaceKind::Plane => (1, 0.0, 0.0),
			SurfaceKind::Cylinder { radius } => (2, radius, 0.0),
			SurfaceKind::Cone { radius, semi_angle } => (3, radius, semi_angle),
			SurfaceKind::Sphere { radius } => (4, radius, 0.0),
			SurfaceKind::Torus { major_radius, minor_radius } => (5, major_radius, minor_radius),
		};
		let (o, z, x) = (surface.origin, surface.axis_z, surface.axis_x);
		let inner = ffi::make_face(kind, o.x, o.y, o.z, z.x, z.y, z.z, x.x, x.y, x.z, p1, p2, &wires).map_err(|e| Error::Validation(format!("face: surface={surface:?}: {}", e.what())))?;
		Ok(Face::new(inner))
	}

	fn id(&self) -> u64 {
		ffi::face_tshape_id(&self.inner)
	}

	fn surface(&self) -> Option<Surface> {
		let (mut ox, mut oy, mut oz) = (0.0_f64, 0.0_f64, 0.0_f64);
		let (mut zx, mut zy, mut zz) = (0.0_f64, 0.0_f64, 0.0_f64);
		let (mut xx, mut xy, mut xz) = (0.0_f64, 0.0_f64, 0.0_f64);
		let (mut p1, mut p2) = (0.0_f64, 0.0_f64);
		let kind = match ffi::face_surface(&self.inner, &mut ox, &mut oy, &mut oz, &mut zx, &mut zy, &mut zz, &mut xx, &mut xy, &mut xz, &mut p1, &mut p2) {
			1 => SurfaceKind::Plane,
			2 => SurfaceKind::Cylinder { radius: p1 },
			3 => SurfaceKind::Cone { radius: p1, semi_angle: p2 },
			4 => SurfaceKind::Sphere { radius: p1 },
			5 => SurfaceKind::Torus { major_radius: p1, minor_radius: p2 },
			_ => return None,
		};
		Some(Surface { origin: DVec3::new(ox, oy, oz), axis_z: DVec3::new(zx, zy, zz), axis_x: DVec3::new(xx, xy, xz), kind })
	}

	fn area(&self) -> f64 {
		ffi::face_surface_area(&self.inner)
	}

	fn center(&self) -> DVec3 {
		let (mut x, mut y, mut z) = (0.0_f64, 0.0_f64, 0.0_f64);
		ffi::face_center_of_mass(&self.inner, &mut x, &mut y, &mut z);
		DVec3::new(x, y, z)
	}

	fn project(&self, p: DVec3) -> (DVec3, DVec3) {
		let (mut cpx, mut cpy, mut cpz) = (0.0_f64, 0.0_f64, 0.0_f64);
		let (mut nx, mut ny, mut nz) = (0.0_f64, 0.0_f64, 0.0_f64);
		// FFI returns false only when OCCT throws or the face is unbounded; a bounded face always has a boundary to fall back on.
		assert!(ffi::face_project_point(&self.inner, p.x, p.y, p.z, &mut cpx, &mut cpy, &mut cpz, &mut nx, &mut ny, &mut nz), "Face::project: OCCT threw or the face has no boundary (this is a bug)");
		(DVec3::new(cpx, cpy, cpz), DVec3::new(nx, ny, nz))
	}

	fn iter_edge(&self) -> impl Iterator<Item = &Edge> + '_ {
		self.edges.get_or_init(|| ffi::face_edges(&self.inner).iter().map(|e_ref| Edge { inner: ffi::clone_edge_handle(e_ref) }).collect()).iter()
	}
}
