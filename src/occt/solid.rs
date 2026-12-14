use super::edge::{wires_from_edges, Edge};
use super::face::Face;
use super::ffi;
use super::vertex::Vertex;
use super::ffi::{RustReader, RustWriter};
use crate::common::color::Color;
use crate::common::error::Error;
use crate::common::frame::Frame;
use crate::common::step::Step;
use crate::traits::{Scale, SolidStruct, Transform};
use glam::DVec3;
use std::io::Write;
use std::sync::OnceLock;

// Color trailer, appended past the BinTools payload (which BinTools::Read ignores): `[b"CDCL"][u32 count][count x (u32 trailer_ids index, f32 r, f32 g, f32 b)]`, LE.

const COLOR_TRAILER_MAGIC: &[u8; 4] = b"CDCL";

// `tail` is `&buf[consumed..]`, the bytes the BRep parser did not take; anything that is not our trailer yields an empty map.
fn read_color_trailer(tail: &[u8]) -> std::collections::HashMap<u32, Color> {
	let mut colormap = std::collections::HashMap::new();
	if tail.len() < 8 || &tail[..4] != COLOR_TRAILER_MAGIC {
		return colormap;
	}
	let count = u32::from_le_bytes(tail[4..8].try_into().unwrap()) as usize;
	// `count` comes from the file, and `usize` is 32-bit on wasm32.
	let Some(end) = count.checked_mul(16).and_then(|n| n.checked_add(8)) else {
		return colormap;
	};
	// `<`, not `!=`: the count self-delimits, so bytes appended after us are not an error.
	if tail.len() < end {
		return colormap;
	}
	for e in tail[8..end].chunks_exact(16) {
		let idx = u32::from_le_bytes(e[0..4].try_into().unwrap());
		let r = f32::from_le_bytes(e[4..8].try_into().unwrap());
		let g = f32::from_le_bytes(e[8..12].try_into().unwrap());
		let b = f32::from_le_bytes(e[12..16].try_into().unwrap());
		colormap.insert(idx, Color { r, g, b });
	}
	colormap
}

// STEP cannot index like this: `try_sew_orphan_faces` shifts every index, so it carries explicit ids instead.
fn trailer_ids(solids: &cxx::CxxVector<ffi::TopoDS_Solid>) -> Vec<u64> {
	// Every solid first, then every solid's faces in the same solid order.
	let faces = solids.iter().flat_map(|s| ffi::solid_faces(s).iter().map(ffi::face_tshape_id).collect::<Vec<_>>());
	solids.iter().map(ffi::solid_tshape_id).chain(faces).collect()
}

fn write_color_trailer<W: Write>(solids: &[&Solid], vec: &cxx::CxxVector<ffi::TopoDS_Solid>, writer: &mut W) -> Result<(), Error> {
	let id_to_index: std::collections::HashMap<u64, u32> = trailer_ids(vec).into_iter().enumerate().map(|(i, id)| (id, i as u32)).collect();
	let colormap: std::collections::HashMap<u64, Color> = solids.iter().flat_map(|s| s.colormap().iter().map(|(&k, &v)| (k, v))).collect();
	// Every solid carries a clone of the shared colormap, so keys of solids not written here have no index and drop out.
	let mut entries: Vec<(u32, f32, f32, f32)> = colormap.iter().filter_map(|(id, rgb)| id_to_index.get(id).map(|&idx| (idx, rgb.r, rgb.g, rgb.b))).collect();
	if entries.is_empty() {
		return Ok(());
	}
	entries.sort_by_key(|e| e.0);

	let mut out = Vec::with_capacity(8 + entries.len() * 16);
	out.extend_from_slice(COLOR_TRAILER_MAGIC);
	out.extend_from_slice(&(entries.len() as u32).to_le_bytes());
	for (idx, r, g, b) in &entries {
		out.extend_from_slice(&idx.to_le_bytes());
		out.extend_from_slice(&r.to_le_bytes());
		out.extend_from_slice(&g.to_le_bytes());
		out.extend_from_slice(&b.to_le_bytes());
	}
	writer.write_all(&out).map_err(Error::Io)
}

// Encode `Frame` into FFI arguments: (kind, ux, uy, uz, aux_spine_edges).
fn encode_orient(orient: Frame<'_>) -> (u32, f64, f64, f64, &[Edge]) {
	match orient {
		Frame::Fixed => (0, 0.0, 0.0, 0.0, &[]),
		Frame::Torsion => (1, 0.0, 0.0, 0.0, &[]),
		Frame::Up(v) => (2, v.x, v.y, v.z, &[]),
		Frame::Auxiliary(edges) => (3, 0.0, 0.0, 0.0, edges),
	}
}

fn remap_colormap_by_order(old_inner: &ffi::TopoDS_Solid, new_inner: &ffi::TopoDS_Solid, old_colormap: &std::collections::HashMap<u64, crate::common::color::Color>) -> std::collections::HashMap<u64, crate::common::color::Color> {
	let mut colormap = std::collections::HashMap::new();
	let old_faces = ffi::solid_faces(old_inner);
	let new_faces = ffi::solid_faces(new_inner);
	for (old_face, new_face) in old_faces.iter().zip(new_faces.iter()) {
		if let Some(&color) = old_colormap.get(&ffi::face_tshape_id(old_face)) {
			colormap.insert(ffi::face_tshape_id(new_face), color);
		}
	}
	// These ops rebuild topology and change the solid's TShape id, so its own colour needs the same remap as the faces.
	if let Some(&color) = old_colormap.get(&ffi::solid_tshape_id(old_inner)) {
		colormap.insert(ffi::solid_tshape_id(new_inner), color);
	}
	colormap
}

/// A single solid topology shape wrapping a `TopoDS_Solid`.
///
/// `inner` is private to prevent external mutation that could break the solid invariant.
/// Use the provided methods to query and transform the solid.
///
/// `edges` / `faces` are lazy `OnceLock` caches populated on first `iter_edge` /
/// `iter_face` call. Since topology-changing ops consume `self` and construct
/// a new `Solid` via `Solid::new`, these caches are invalidated automatically
/// (new instance → fresh `OnceLock::new()`). See
/// `notes/20260420-OCCTトポロジ不変性と設計含意.md`.
/// One source node from a STEP XDE assembly tree.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct StepAssemblyNode {
    pub name: String,
    /// Parent node index; None denotes a document root.
    pub parent: Option<usize>,
    pub is_assembly: bool,
}

/// STEP geometry paired with its owning source assembly node.
#[derive(Debug)]
pub struct StepAssemblyData {
    pub nodes: Vec<StepAssemblyNode>,
    /// (node_index, solid) pairs. Multiple solids may belong to one part node.
    pub solids: Vec<(usize, Solid)>,
}

/// A unique STEP/XDE part definition in its own local coordinate system.
#[derive(Debug)]
pub struct StepAssemblyDefinition {
    /// Definition index, unique within this imported STEP document.
    pub id: usize,
    pub name: String,
    /// Local B-Reps. A definition can contain more than one solid.
    pub solids: Vec<Solid>,
}

/// One occurrence in the STEP/XDE assembly tree.
#[derive(Debug, Clone)]
pub struct StepAssemblyInstanceNode {
    pub name: String,
    pub parent: Option<usize>,
    pub is_assembly: bool,
    /// Index into `StepAssemblyInstanceData::definitions`; None for assembly
    /// nodes and leaf nodes without solid geometry.
    pub definition_id: Option<usize>,
    /// Node-local to world transform, column-major 4x4 affine matrix.
    /// For part occurrences this maps the shared definition's local geometry to world.
    pub transform: glam::DMat4,
    /// Per-occurrence color overrides keyed by local B-Rep TShape ID.
    pub colormap: std::collections::HashMap<u64, crate::common::color::Color>,
}

/// STEP/XDE result with shared local definitions and separately placed occurrences.
#[derive(Debug)]
pub struct StepAssemblyInstanceData {
    pub definitions: Vec<StepAssemblyDefinition>,
    pub nodes: Vec<StepAssemblyInstanceNode>,
}

/// A unique local definition and its tessellated, definition-space geometry.
#[derive(Debug)]
pub struct StepAssemblyDefinitionMesh {
    pub id: usize,
    pub name: String,
    pub mesh: crate::common::mesh::Mesh,
}

/// Background-worker-friendly XDE result: local meshes plus occurrence transforms.
#[derive(Debug)]
pub struct StepAssemblyInstanceMeshData {
    pub definitions: Vec<StepAssemblyDefinitionMesh>,
    pub nodes: Vec<StepAssemblyInstanceNode>,
}

impl StepAssemblyInstanceMeshData {
    /// Resolve definition mesh colors and occurrence overrides for one instance.
    pub fn effective_colormap(&self, occurrence_index: usize) -> Option<std::collections::HashMap<u64, Color>> {
        let occurrence = self.nodes.get(occurrence_index)?;
        let mut colors = std::collections::HashMap::new();
        if let Some(definition_id) = occurrence.definition_id {
            let definition = self.definitions.get(definition_id)?;
            colors.extend(definition.mesh.colormap.iter().map(|(&id, &color)| (id, color)));
        }
        colors.extend(occurrence.colormap.iter().map(|(&id, &color)| (id, color)));
        Some(colors)
    }
}

impl StepAssemblyInstanceData {
    /// Resolve the colors visible on one occurrence. Definition-level solid/face
    /// colors are the base; occurrence-level XDE styles override matching topology.
    pub fn effective_colormap(&self, occurrence_index: usize) -> Option<std::collections::HashMap<u64, Color>> {
        let occurrence = self.nodes.get(occurrence_index)?;
        let mut colors = std::collections::HashMap::new();
        if let Some(definition_id) = occurrence.definition_id {
            let definition = self.definitions.get(definition_id)?;
            for solid in &definition.solids {
                colors.extend(solid.colormap().iter().map(|(&id, &color)| (id, color)));
            }
        }
        colors.extend(occurrence.colormap.iter().map(|(&id, &color)| (id, color)));
        Some(colors)
    }
}

pub struct Solid {
	pub(crate) inner: cxx::UniquePtr<ffi::TopoDS_Solid>,
	edges: OnceLock<Vec<Edge>>,
	faces: OnceLock<Vec<Face>>,
	vertices: OnceLock<Vec<Vertex>>,
	// Keyed by a face's TShape id, or by `Solid::id()` for the solid as a whole; a face colour wins. Other solids' keys may be present (`from_ffi`).
	colormap: std::collections::HashMap<u64, crate::common::color::Color>,
	// OCCT builder lineage as flat `[post_id, src_id, ...]` TShape* pairs for faces, edges and vertices; kept across translate/rotate/color and empty for primitives, I/O reads and after deep Clone.
	history: Vec<u64>,
}

impl Solid {
	// Create a `Solid` from a `TopoDS_Solid`.
	pub(crate) fn new(inner: cxx::UniquePtr<ffi::TopoDS_Solid>, colormap: std::collections::HashMap<u64, crate::common::color::Color>, history: Vec<u64>) -> Self {
		Solid { inner, edges: OnceLock::new(), faces: OnceLock::new(), vertices: OnceLock::new(), colormap, history }
	}

	/// Read STEP through OCCT XDE, preserving assembly/component names and placements.
	pub fn read_step_assembly<R: std::io::Read>(reader: &mut R) -> Result<StepAssemblyData, Error> {
		super::io::read_step_assembly(reader)
	}

	/// Read STEP/XDE with one local B-Rep set per unique part definition and
	/// a separate world transform for every assembly occurrence.
	pub fn read_step_assembly_instances<R: std::io::Read>(reader: &mut R) -> Result<StepAssemblyInstanceData, Error> {
		super::io::read_step_assembly_instances(reader)
	}

	/// Read an XDE assembly and tessellate each unique local definition once.
	/// The returned data contains only Rust-owned mesh buffers and occurrence
	/// metadata, so callers can move it from a background worker to the UI thread.
	pub fn read_step_assembly_instance_mesh<R: std::io::Read>(
		reader: &mut R,
		options: crate::common::mesh::Tessellation,
	) -> Result<StepAssemblyInstanceMeshData, Error> {
		let assembly = super::io::read_step_assembly_instances(reader)?;
		let mut definitions = Vec::with_capacity(assembly.definitions.len());
		for definition in assembly.definitions {
			let mesh = if definition.solids.is_empty() {
				crate::common::mesh::Mesh {
					vertices: Vec::new(),
					normals: Vec::new(),
					indices: Vec::new(),
					face_ids: Vec::new(),
					colormap: std::collections::HashMap::new(),
					edges: Vec::new(),
				}
			} else {
				super::io::mesh_with_parallel(definition.solids.iter(), options, true)?
			};
			definitions.push(StepAssemblyDefinitionMesh {
				id: definition.id,
				name: definition.name,
				mesh,
			});
		}
		Ok(StepAssemblyInstanceMeshData { definitions, nodes: assembly.nodes })
	}


	/// Intersect this solid with an infinite plane using OCCT's exact section algorithm.
	/// Returned edges retain their native analytic/B-spline geometry; no tessellation
	/// or polygonal approximation is performed.
	pub fn section_by_plane(&self, origin: DVec3, normal: DVec3, tolerance: f64) -> Result<Vec<super::edge::Edge>, Error> {
		if !origin.is_finite() || !normal.is_finite() || normal.length_squared() <= 1.0e-20
			|| !tolerance.is_finite() || tolerance <= 0.0 {
			return Err(Error::Validation("section plane and tolerance must be finite; normal and tolerance must be non-zero".into()));
		}
		let n = normal.normalize();
		let mut edges = ffi::edge_vec_new();
		ffi::solid_section(&self.inner, origin.x, origin.y, origin.z, n.x, n.y, n.z,
			tolerance, edges.pin_mut())
			.map_err(|e| Error::Validation(format!("OCCT section failed: {}", e.what())))?;
		Ok(edges.iter().map(|edge| super::edge::Edge { inner: ffi::clone_edge_handle(edge) }).collect())
	}

	/// Compute exact orthographic hidden-line removal with OCCT's HLRBRep_Algo.
	/// The returned curves remain native TopoDS_Edge geometry in the projection plane.
	pub fn hidden_line_removal(&self, origin: DVec3, direction: DVec3, right: DVec3, tolerance: f64) -> Result<super::hlr::HlrResult, Error> {
		if !origin.is_finite() || !direction.is_finite() || !right.is_finite() || !tolerance.is_finite() || tolerance <= 0.0
			|| direction.length_squared() <= 1.0e-20 || right.length_squared() <= 1.0e-20 {
			return Err(Error::Validation("HLR frame vectors must be finite and non-zero".into()));
		}
		let d = direction.normalize();
		let r = right.normalize();
		if d.dot(r).abs() > 1.0e-8 {
			return Err(Error::Validation("HLR view direction and right vector must be perpendicular".into()));
		}
		let mut visible = ffi::edge_vec_new();
		let mut hidden = ffi::edge_vec_new();
		let mut outline = ffi::edge_vec_new();
		ffi::solid_hlr(&self.inner, origin.x,origin.y,origin.z,d.x,d.y,d.z,r.x,r.y,r.z,
			tolerance, visible.pin_mut(), hidden.pin_mut(), outline.pin_mut())
			.map_err(|e| Error::Validation(format!("OCCT HLR failed: {}", e.what())))?;
		let collect = |raw: &cxx::CxxVector<ffi::TopoDS_Edge>| raw.iter().map(|edge| Edge { inner: ffi::clone_edge_handle(edge) }).collect();
		Ok(super::hlr::HlrResult { visible_edges: collect(&visible), hidden_edges: collect(&hidden), outline_edges: collect(&outline) })
	}

	// ==================== Internal accessors ====================

	// Borrow the underlying `TopoDS_Solid` (crate-internal only).
	pub(crate) fn inner(&self) -> &ffi::TopoDS_Solid {
		&self.inner
	}

	// Collect solids into the `std::vector` the multi-solid FFI calls take (shallow handle copies).
	pub(super) fn to_ffi<'a>(solids: impl IntoIterator<Item = &'a Solid>) -> cxx::UniquePtr<cxx::CxxVector<ffi::TopoDS_Solid>> {
		let mut vec = ffi::shape_vec_new();
		for s in solids {
			ffi::shape_vec_push(vec.pin_mut(), &s.inner);
		}
		vec
	}

	// Wrap each FFI solid with only history pairs whose result TShape belongs to it.
	// Keep all supported subshape kinds: Face, Edge and Vertex. Filtering by faces
	// alone silently discards the edge/vertex lineage needed by persistent selections.
	pub(super) fn from_ffi(solids: &cxx::CxxVector<ffi::TopoDS_Solid>, colormap: &std::collections::HashMap<u64, crate::common::color::Color>, history: &[u64]) -> Vec<Solid> {
		solids
			.iter()
			.map(|s| {
				let mut local: std::collections::HashSet<u64> = ffi::solid_faces(s).iter().map(ffi::face_tshape_id).collect();
				local.extend(ffi::solid_edges(s).iter().map(ffi::edge_tshape_id));
				local.extend(ffi::solid_vertices(s).iter().map(ffi::vertex_tshape_id));
				let history = history.chunks_exact(2).filter(|p| local.contains(&p[0])).flatten().copied().collect();
				Solid::new(ffi::clone_solid_handle(s), colormap.clone(), history)
			})
			.collect()
	}

	// ==================== Color accessors ====================

	/// Validate the complete OCCT B-Rep topology and geometry with BRepCheck_Analyzer.
	pub fn is_valid(&self) -> bool {
		ffi::shape_is_valid(&self.inner)
	}

	/// Create a shallow handle clone that preserves OCCT TShape identity and
	/// builder-history tokens. Unlike Rust's deep Clone, this is suitable for
	/// retaining a pre-edit shape while its successor is built and history-mapped.
	pub fn shallow_clone(&self) -> Self {
		Solid::new(ffi::clone_solid_handle(&self.inner), self.colormap.clone(), self.history.clone())
	}

	/// Iterate unique exact vertices, preserving OCCT TShape identity.
	pub fn iter_vertex(&self) -> impl Iterator<Item = &Vertex> + '_ {
		self.vertices.get_or_init(|| ffi::solid_vertices(&self.inner).iter()
			.map(|vertex| Vertex { inner: ffi::clone_vertex_handle(vertex) })
			.collect()).iter()
	}

	/// Read-only access to the per-face colormap.
	pub fn colormap(&self) -> &std::collections::HashMap<u64, crate::common::color::Color> {
		&self.colormap
	}

	/// Mutable access to the per-face colormap.
	pub fn colormap_mut(&mut self) -> &mut std::collections::HashMap<u64, crate::common::color::Color> {
		&mut self.colormap
	}

	// Carry face colours across mixed subshape history pairs (only face TShape IDs can match colormap keys), and carry the solid's own colour onto the new solid.
	fn remap_colormap(&self, new_inner: &ffi::TopoDS_Solid, history: &[u64]) -> std::collections::HashMap<u64, crate::common::color::Color> {
		let mut colormap: std::collections::HashMap<u64, crate::common::color::Color> = history.chunks_exact(2).filter_map(|p| Some((p[0], *self.colormap.get(&p[1])?))).collect();
		// Only face entries have per-face colour keys; the solid's own colour is carried across by hand.
		if let Some(&color) = self.colormap.get(&ffi::solid_tshape_id(&self.inner)) {
			colormap.insert(ffi::solid_tshape_id(new_inner), color);
		}
		colormap
	}
}

impl std::fmt::Debug for Solid {
	fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
		write!(f, "Solid({}, center={:?}, faces={}, edges={})", self.id(), self.center(), self.iter_face().count(), self.iter_edge().count())
	}
}

impl SolidStruct for Solid {
	type Edge = Edge;
	type Face = Face;

	// ==================== Identity ====================

	fn id(&self) -> u64 {
		ffi::solid_tshape_id(&self.inner)
	}

	// ==================== Constructors ====================

	fn cube(corner0: DVec3, corner1: DVec3) -> Solid {
		let inner = ffi::make_box(corner0.x, corner0.y, corner0.z, corner1.x, corner1.y, corner1.z);
		Solid::new(inner, std::collections::HashMap::new(), Default::default())
	}

	fn cylinder(r: f64, height: DVec3) -> Solid {
		let inner = ffi::make_cylinder(0.0, 0.0, 0.0, height.x, height.y, height.z, r, height.length());
		Solid::new(inner, std::collections::HashMap::new(), Default::default())
	}

	fn sphere(radius: f64) -> Solid {
		let inner = ffi::make_sphere(0.0, 0.0, 0.0, radius);
		Solid::new(inner, std::collections::HashMap::new(), Default::default())
	}

	fn cone(r1: f64, r2: f64, height: DVec3) -> Solid {
		let inner = ffi::make_cone(0.0, 0.0, 0.0, height.x, height.y, height.z, r1, r2, height.length());
		Solid::new(inner, std::collections::HashMap::new(), Default::default())
	}

	fn torus(r1: f64, r2: f64, axis: DVec3) -> Solid {
		let inner = ffi::make_torus(0.0, 0.0, 0.0, axis.x, axis.y, axis.z, r1, r2);
		Solid::new(inner, std::collections::HashMap::new(), Default::default())
	}

	fn half_space(plane_origin: DVec3, plane_normal: DVec3) -> Solid {
		let inner = ffi::make_half_space(plane_origin.x, plane_origin.y, plane_origin.z, plane_normal.x, plane_normal.y, plane_normal.z);
		Solid::new(inner, std::collections::HashMap::new(), Default::default())
	}

	// Topology iteration: `iter_edge` / `iter_face` fill `OnceLock` caches lazily; topology-changing ops build a fresh `Solid`, which resets them.

	fn iter_edge(&self) -> impl Iterator<Item = &Edge> + '_ {
		self.edges.get_or_init(|| ffi::solid_edges(&self.inner).iter().map(|e_ref| Edge { inner: ffi::clone_edge_handle(e_ref) }).collect()).iter()
	}

	fn iter_face(&self) -> impl Iterator<Item = &Face> + '_ {
		self.faces.get_or_init(|| ffi::solid_faces(&self.inner).iter().map(|f_ref| Face::new(ffi::clone_face_handle(f_ref))).collect()).iter()
	}

	/// OCCT [result TShape ID, source TShape ID] pairs for face, edge and vertex descendants.
	/// The stream is read-only; callers must reject missing or ambiguous descendants.
	fn iter_history(&self) -> impl Iterator<Item = [u64; 2]> + '_ {
		self.history.chunks_exact(2).map(|c| [c[0], c[1]])
	}

	fn extrude<'a>(profile: impl IntoIterator<Item = &'a Edge>, dir: DVec3) -> Result<Self, Error> {
		let shape = wires_from_edges(profile).and_then(|w| ffi::make_extrude(&w, dir.x, dir.y, dir.z)).map_err(|e| Error::Extrude(e.what().into()))?;
		Ok(Solid::new(shape, std::collections::HashMap::new(), Default::default()))
	}

	fn revolve<'a>(profile: impl IntoIterator<Item = &'a Edge>, axis_origin: DVec3, axis_direction: DVec3, angle: f64) -> Result<Self, Error> {
		let shape = wires_from_edges(profile).and_then(|w| ffi::make_revolve(&w, axis_origin.x, axis_origin.y, axis_origin.z, axis_direction.x, axis_direction.y, axis_direction.z, angle)).map_err(|e| Error::Revolve(format!("angle={angle} about {axis_direction:?} through {axis_origin:?}: {}", e.what())))?;
		Ok(Solid::new(shape, std::collections::HashMap::new(), Default::default()))
	}

	fn shell<'a>(&self, thickness: f64, open_faces: impl IntoIterator<Item = &'a Face>) -> Result<Self, Error> {
		let mut face_vec = ffi::face_vec_new();
		for f in open_faces {
			ffi::face_vec_push(face_vec.pin_mut(), &f.inner);
		}
		let mut history: Vec<u64> = Default::default();
		let shape = ffi::builder_thick_solid(&self.inner, &face_vec, thickness, &mut history).map_err(|e| Error::Shell(format!("thickness={thickness} incompatible with the geometry, or self-intersecting offset ({} open face(s)): {}", face_vec.len(), e.what())))?;
		let colormap = self.remap_colormap(&shape, &history);
		Ok(Solid::new(shape, colormap, history))
	}

	// ==================== Fillet / Chamfer ====================

	fn fillet_edges<'a>(&self, radius: f64, edges: impl IntoIterator<Item = &'a Edge>) -> Result<Self, Error> {
		let mut edge_vec = ffi::edge_vec_new();
		for e in edges {
			ffi::edge_vec_push(edge_vec.pin_mut(), &e.inner);
		}
		let mut history: Vec<u64> = Default::default();
		let shape = ffi::builder_fillet(&self.inner, &edge_vec, radius, &mut history).map_err(|e| Error::Fillet(format!("radius={radius} does not fit the local geometry on {} edge(s): {}", edge_vec.len(), e.what())))?;
		let colormap = self.remap_colormap(&shape, &history);
		Ok(Solid::new(shape, colormap, history))
	}

	fn chamfer_edges<'a>(&self, distance: f64, edges: impl IntoIterator<Item = &'a Edge>) -> Result<Self, Error> {
		let mut edge_vec = ffi::edge_vec_new();
		for e in edges {
			ffi::edge_vec_push(edge_vec.pin_mut(), &e.inner);
		}
		let mut history: Vec<u64> = Default::default();
		let shape = ffi::builder_chamfer(&self.inner, &edge_vec, distance, &mut history).map_err(|e| Error::Chamfer(format!("distance={distance} does not fit the local geometry on {} edge(s): {}", edge_vec.len(), e.what())))?;
		let colormap = self.remap_colormap(&shape, &history);
		Ok(Solid::new(shape, colormap, history))
	}

	fn sweep<'a, 'b, 'c>(profile: impl IntoIterator<Item = &'a Edge>, spine: impl IntoIterator<Item = &'b Edge>, orient: Frame<'c>) -> Result<Self, Error> {
		let (profile, spine): (Vec<&Edge>, Vec<&Edge>) = (profile.into_iter().collect(), spine.into_iter().collect());
		let (kind, ux, uy, uz, aux) = encode_orient(orient);
		let shape = (|| {
			let (p, s, a) = (wires_from_edges(profile.iter().copied())?, wires_from_edges(spine.iter().copied())?, wires_from_edges(aux)?);
			ffi::make_pipe_shell(&p, &s, kind, ux, uy, uz, &a)
		})()
		.map_err(|e| Error::Sweep(format!("profile ({} edge(s)) could not be swept along the spine ({} edge(s)): {}", profile.len(), spine.len(), e.what())))?;
		Ok(Solid::new(shape, std::collections::HashMap::new(), Default::default()))
	}

	// ==================== Loft / ThruSections ====================

	fn loft<'a, I: IntoIterator<Item = &'a Edge>, S: IntoIterator<Item = I>>(sections: S, ruled: bool) -> Result<Self, Error>
	where
		Edge: 'a,
	{
		let mut all_edges: Vec<&Edge> = Vec::new();
		let mut section_count = 0usize;

		for sec in sections {
			let mut count = 0u32;
			for edge in sec {
				all_edges.push(edge);
				count += 1;
			}
			if count == 0 {
				return Err(Error::Loft(format!("loft: section {} is empty (each section must contain ≥1 edge)", section_count)));
			}
			section_count += 1;
		}

		if section_count < 2 {
			return Err(Error::Loft(format!("loft: need ≥2 sections, got {} (a single section has no thickness to skin across)", section_count)));
		}

		// Each section closes on itself, so the flattened edges chain back into one wire per section.
		let sections = wires_from_edges(all_edges).map_err(|e| Error::Loft(format!("loft: {}", e.what())))?;
		if sections.len() != section_count {
			return Err(Error::Loft(format!("loft: {section_count} sections chain into {} wires; each section must close a loop", sections.len())));
		}
		let shape = ffi::make_loft(&sections, ruled).map_err(|e| Error::Loft(format!("loft: OCCT BRepOffsetAPI_ThruSections failed (sections={section_count}, ruled={ruled}): {}", e.what())))?;
		Ok(Solid::new(shape, std::collections::HashMap::new(), Default::default()))
	}

	fn sew<'a>(faces: impl IntoIterator<Item = &'a Face>, tolerance: f64) -> Result<Self, Error>
	where
		Face: 'a,
	{
		let mut face_vec = ffi::face_vec_new();
		let mut count = 0usize;
		for f in faces {
			ffi::face_vec_push(face_vec.pin_mut(), &f.inner);
			count += 1;
		}
		if count == 0 {
			return Err(Error::Sew("sew: no faces given (need a face set forming one closed shell)".into()));
		}
		let shape = ffi::make_sewn_solid(&face_vec, tolerance).map_err(|e| Error::Sew(format!("sew: {count} faces do not form exactly one closed shell within tolerance {tolerance}: {}", e.what())))?;
		Ok(Solid::new(shape, std::collections::HashMap::new(), Default::default()))
	}

	// ==================== Offset surface ====================

	fn offset<'a>(&self, offset: f64, faces: impl IntoIterator<Item = &'a Face>) -> Result<Self, Error> {
		let mut face_vec = ffi::face_vec_new();
		for f in faces {
			ffi::face_vec_push(face_vec.pin_mut(), &f.inner);
		}
		let mut history: Vec<u64> = Default::default();
		let shape = ffi::make_offset(&self.inner, &face_vec, offset, Edge::precision_distance(), &mut history).map_err(|e| Error::Offset(format!("offset: OCCT BRepOffset_MakeOffset failed (offset={offset}): {}", e.what())))?;
		let colormap = self.remap_colormap(&shape, &history);
		Ok(Solid::new(shape, colormap, history))
	}

	fn bspline(u: usize, v: usize, u_periodic: bool, v_periodic: bool, point: impl Fn(usize, usize) -> DVec3) -> Result<Self, Error> {
		if u.min(v) < 3 {
			return Err(Error::Bspline(format!("grid is too small (u={u}, v={v}, u_periodic={u_periodic}, v_periodic={v_periodic})")));
		}

		let coords: Vec<f64> = (0..u * v).flat_map(|k| point(k / v, k % v).to_array()).collect();

		let shape = ffi::make_bspline_solid(&coords, u as u32, v as u32, u_periodic, v_periodic).map_err(|e| Error::Bspline(format!("OCCT construction failed (u={u}, v={v}, u_periodic={u_periodic}, v_periodic={v_periodic}): {}", e.what())))?;
		Ok(Solid::new(shape, std::collections::HashMap::new(), Default::default()))
	}

	fn clean(&self) -> Result<Self, Error> {
		let mut history: Vec<u64> = Default::default();
		let inner = ffi::builder_clean(&self.inner, &mut history).map_err(|e| Error::Clean(e.what().into()))?;
		let colormap = self.remap_colormap(&inner, &history);
		Ok(Solid::new(inner, colormap, history))
	}

	// ==================== Boolean primitive ====================

	fn boolean_build<'a>(solids: impl IntoIterator<Item = &'a Self>, clauses: &[i64]) -> Result<Vec<Self>, Error>
	where
		Self: 'a,
	{
		// CellsBuilder ベースの一括評価。DIMACS-flat DNF (`clauses`) を C++ 側に渡す。
		let solids: Vec<&Solid> = solids.into_iter().collect();
		if solids.is_empty() || clauses.is_empty() {
			return Err(Error::NotOne(0));
		}
		debug_assert!(clauses.last() == Some(&0), "clauses must be 0-terminated");

		let solid_vec = Solid::to_ffi(solids.iter().copied());
		let mut history: Vec<u64> = Default::default();
		let result = ffi::builder_cells(&solid_vec, clauses, &mut history).map_err(|e| Error::Boolean(e.what().into()))?;

		let colormap = {
			let mut m = std::collections::HashMap::new();
			for pair in history.chunks_exact(2) {
				for s in &solids {
					if let Some(&c) = s.colormap.get(&pair[1]) {
						m.entry(pair[0]).or_insert(c);
						break;
					}
				}
			}
			m
		};

		// No history carries a solid colour, so the result takes the left operand's, as Fusion 360 does.
		let solid_color = solids[0].colormap.get(&solids[0].id()).copied();

		let mut out = Solid::from_ffi(&result, &colormap, &history);
		// Only now do the result solids exist, so only now can their ids be keyed.
		if let Some(c) = solid_color {
			for s in &mut out {
				let id = s.id();
				s.colormap_mut().insert(id, c);
			}
		}
		Ok(out)
	}

	// ==================== I/O ====================

	fn read_step<R: std::io::Read>(reader: &mut R, step: Step) -> Result<Vec<Self>, Error> {
		let mut rust_reader = RustReader::from_ref(reader);
		let mut ids: Vec<u64> = Default::default();
		let mut rgb: Vec<f32> = Default::default();
		let solids = ffi::read_step_color_stream(&mut rust_reader, step.unit as u8, &mut ids, &mut rgb).map_err(|e| Error::Io(std::io::Error::new(std::io::ErrorKind::InvalidData, format!("step: {}", e.what()))))?;
		let colormap: std::collections::HashMap<u64, Color> = ids.into_iter().zip(rgb.chunks_exact(3)).map(|(id, c)| (id, Color { r: c[0], g: c[1], b: c[2] })).collect();
		Ok(Solid::from_ffi(&solids, &colormap, &[]))
	}

	fn read_brep<R: std::io::Read>(reader: &mut R) -> Result<Vec<Self>, Error> {
		// Buffered whole: `BinTools::Read` seeks backwards to resolve shared sub-shapes, so it cannot read a sequential stream.
		let mut buf = Vec::new();
		reader.read_to_end(&mut buf)?;

		// Payload length — where a trailer would begin. Unwritten, and unread, on error.
		let mut consumed = 0usize;
		let solids = ffi::read_brep_stream(&buf, &mut consumed).map_err(|e| Error::Io(std::io::Error::new(std::io::ErrorKind::InvalidData, format!("brep: {}", e.what()))))?;

		let ids = trailer_ids(&solids);
		let colormap = read_color_trailer(buf.get(consumed..).unwrap_or_default()).into_iter().filter_map(|(idx, color)| ids.get(idx as usize).map(|&id| (id, color))).collect();
		Ok(Solid::from_ffi(&solids, &colormap, &[]))
	}

	fn write_step<'a, W: std::io::Write>(solids: impl IntoIterator<Item = &'a Self>, writer: &mut W, step: Step) -> Result<(), Error>
	where
		Self: 'a,
	{
		let solids: Vec<&Solid> = solids.into_iter().collect();
		let vec = Solid::to_ffi(solids.iter().copied());
		// A key repeated across solids is sent twice; C++ keeps the later one.
		let mut ids: Vec<u64> = Vec::new();
		let mut rgb: Vec<f32> = Vec::new();
		for (&id, c) in solids.iter().flat_map(|s| s.colormap()) {
			ids.push(id);
			rgb.extend_from_slice(&[c.r, c.g, c.b]);
		}
		let mut rust_writer = RustWriter::from_ref(writer);
		ffi::write_step_color_stream(&vec, &ids, &rgb, step.assembly as u8, step.unit as u8, &mut rust_writer).map_err(|e| Error::Io(std::io::Error::other(format!("step: {}", e.what()))))
	}

	fn write_brep<'a, W: std::io::Write>(solids: impl IntoIterator<Item = &'a Self>, writer: &mut W) -> Result<(), Error>
	where
		Self: 'a,
	{
		let solids: Vec<&Solid> = solids.into_iter().collect();
		let vec = Solid::to_ffi(solids.iter().copied());
		{
			// Scoped: the streambuf flushes on drop, so the payload lands before the trailer.
			let mut rust_writer = RustWriter::from_ref(writer);
			ffi::write_brep_stream(&vec, &mut rust_writer).map_err(|e| Error::Io(std::io::Error::other(format!("brep: {}", e.what()))))?;
		}
		write_color_trailer(&solids, &vec, writer)?;
		Ok(())
	}

	fn mesh<'a>(solids: impl IntoIterator<Item = &'a Self>, options: crate::common::mesh::Tessellation) -> Result<crate::common::mesh::Mesh, Error>
	where
		Self: 'a,
	{
		use crate::common::mesh::Mesh;

		let solids: Vec<&Solid> = solids.into_iter().collect();
		// `Mesh` has only a face level, so a solid-level colour is expanded onto its faces here.
		let face_colors = {
			let mut map = std::collections::HashMap::new();
			for s in solids.iter().copied() {
				if let Some(&c) = s.colormap().get(&s.id()) {
					for f in ffi::solid_faces(s.inner()).iter() {
						map.insert(ffi::face_tshape_id(f), c);
					}
				}
				// Face colours are the more specific style and win over the solid's.
				map.extend(s.colormap().iter().map(|(&k, &v)| (k, v)));
			}
			map
		};

		let data = ffi::mesh_shape(&Solid::to_ffi(solids.iter().copied()), options.deflection_linear, options.deflection_angular, options.relative_linear, true);
		if !data.success {
			return Err(Error::Tesselation);
		}
		let vertex_count = data.vertices.len() / 3;
		let vertices: Vec<DVec3> = (0..vertex_count).map(|i| DVec3::new(data.vertices[i * 3], data.vertices[i * 3 + 1], data.vertices[i * 3 + 2])).collect();
		let normals: Vec<DVec3> = (0..vertex_count).map(|i| DVec3::new(data.normals[i * 3], data.normals[i * 3 + 1], data.normals[i * 3 + 2])).collect();
		let indices: Vec<usize> = data.indices.iter().map(|&i| i as usize).collect();
		let face_ids = data.face_tshape_ids;

		// Topological edge polylines, NaN-separated; `relative_linear` applies to surfaces only, so edges take `deflection_linear` as an absolute chord.
		let mut edges: Vec<DVec3> = Vec::new();
		let solid_edges: Vec<_> = solids.iter().map(|s| ffi::solid_edges(s.inner())).collect();
		for e in solid_edges.iter().flat_map(|v| v.iter()) {
			let segs = ffi::edge_approximation_segments(e, options.deflection_linear, options.deflection_angular, options.relative_linear);
			if segs.len() < 6 {
				continue; // fewer than 2 points — nothing to draw
			}
			if !edges.is_empty() {
				edges.push(DVec3::NAN);
			}
			for c in segs.chunks_exact(3) {
				edges.push(DVec3::new(c[0], c[1], c[2]));
			}
		}

		let colormap = {
			let mut map = std::collections::HashMap::new();
			for &fid in &face_ids {
				if let Some(&color) = face_colors.get(&fid) {
					map.insert(fid, color);
				}
			}
			map
		};

		Ok(Mesh { vertices, normals, indices, face_ids, colormap, edges })
	}

	// ==================== Queries ====================

	fn volume(&self) -> f64 {
		ffi::shape_volume(&self.inner)
	}

	fn center(&self) -> DVec3 {
		let (mut x, mut y, mut z) = (0.0_f64, 0.0_f64, 0.0_f64);
		ffi::shape_center_of_mass(&self.inner, &mut x, &mut y, &mut z);
		DVec3::new(x, y, z)
	}

	fn inertia(&self) -> glam::DMat3 {
		let (mut m00, mut m01, mut m02) = (0.0_f64, 0.0_f64, 0.0_f64);
		let (mut m10, mut m11, mut m12) = (0.0_f64, 0.0_f64, 0.0_f64);
		let (mut m20, mut m21, mut m22) = (0.0_f64, 0.0_f64, 0.0_f64);
		ffi::shape_inertia_tensor(&self.inner, &mut m00, &mut m01, &mut m02, &mut m10, &mut m11, &mut m12, &mut m20, &mut m21, &mut m22);
		// OCCT fills row-major and DMat3::from_cols_array is column-major, hence the transposed order.
		glam::DMat3::from_cols_array(&[m00, m10, m20, m01, m11, m21, m02, m12, m22])
	}

	fn contains(&self, point: DVec3) -> bool {
		ffi::shape_contains_point(&self.inner, point.x, point.y, point.z)
	}

	fn bounding_box(&self) -> [DVec3; 2] {
		let (mut xmin, mut ymin, mut zmin) = (0.0_f64, 0.0_f64, 0.0_f64);
		let (mut xmax, mut ymax, mut zmax) = (0.0_f64, 0.0_f64, 0.0_f64);
		ffi::shape_bounding_box(&self.inner, &mut xmin, &mut ymin, &mut zmin, &mut xmax, &mut ymax, &mut zmax);
		[DVec3::new(xmin, ymin, zmin), DVec3::new(xmax, ymax, zmax)]
	}

	fn color(self, color: impl Into<crate::common::color::Color>) -> Self {
		let c = color.into();
		// Painting the whole solid drops the existing face colours.
		let colormap = std::collections::HashMap::from([(ffi::solid_tshape_id(&self.inner), c)]);
		Self::new(self.inner, colormap, self.history)
	}

	fn color_clear(self) -> Self {
		Self::new(self.inner, std::collections::HashMap::new(), self.history)
	}
}

impl Scale for Solid {
	// Unlike translate/rotate, these cannot use shape.Moved(): a scaled or mirrored TopLoc_Location breaks downstream algorithms, so BRepBuilderAPI_Transform rebuilds the topology and every id changes. See https://dev.opencascade.org/content/how-scale-or-mirror-shape

	fn scale(&self, center: DVec3, factor: f64) -> Self {
		let inner = ffi::transform_scale(&self.inner, center.x, center.y, center.z, factor).unwrap_or_else(|e| panic!("Solid::scale: {}", e.what()));
		let colormap = remap_colormap_by_order(&self.inner, &inner, &self.colormap);
		// post_ids in the old `history` no longer exist, so it is dropped.
		Solid::new(inner, colormap, Default::default())
	}

	fn mirror(&self, plane_origin: DVec3, plane_normal: DVec3) -> Self {
		let inner = ffi::transform_mirror(&self.inner, plane_origin.x, plane_origin.y, plane_origin.z, plane_normal.x, plane_normal.y, plane_normal.z).unwrap_or_else(|e| panic!("Solid::mirror: {}", e.what()));
		let colormap = remap_colormap_by_order(&self.inner, &inner, &self.colormap);
		Solid::new(inner, colormap, Default::default())
	}
}

impl Transform for Solid {
	fn shallow(&self) -> Self {
		Solid::new(ffi::clone_solid_handle(&self.inner), self.colormap.clone(), self.history.clone())
	}

	fn translate(self, translation: DVec3) -> Self {
		let inner = ffi::transform_translate(&self.inner, translation.x, translation.y, translation.z);
		// shape.Moved() shares the TShape but changes Location, so Solid::new resets the edge/face caches; `history` stays valid because ids are unchanged.
		Solid::new(inner, self.colormap, self.history)
	}

	fn rotate(self, axis_origin: DVec3, axis_direction: DVec3, angle: f64) -> Self {
		let inner = ffi::transform_rotate(&self.inner, axis_origin.x, axis_origin.y, axis_origin.z, axis_direction.x, axis_direction.y, axis_direction.z, angle).unwrap_or_else(|e| panic!("Solid::rotate: {}", e.what()));
		Solid::new(inner, self.colormap, self.history)
	}
}

impl Clone for Solid {
	fn clone(&self) -> Self {
		let inner = ffi::deep_copy(&self.inner);
		let colormap = remap_colormap_by_order(&self.inner, &inner, &self.colormap);
		// deep_copy rebuilds topology, so `history` no longer points at this shape's faces: drop it.
		Solid::new(inner, colormap, Default::default())
	}
}

#[cfg(test)]
mod history_tests {
    use super::*;
    use glam::DVec3;

    #[test]
    fn ffi_solid_wrapping_retains_face_edge_and_vertex_history_pairs() {
        let source = Solid::cube(DVec3::ZERO, DVec3::splat(10.0));
        let face_id = source.iter_face().next().unwrap().id();
        let edge_id = source.iter_edge().next().unwrap().id();
        let vertex_id = source.iter_vertex().next().unwrap().id();
        let history = vec![face_id, face_id, edge_id, edge_id, vertex_id, vertex_id];

        let mut solids = ffi::shape_vec_new();
        ffi::shape_vec_push(solids.pin_mut(), &source.inner);
        let mut wrapped = Solid::from_ffi(&solids, &std::collections::HashMap::new(), &history);
        let wrapped = wrapped.pop().expect("one wrapped solid");
        let retained: std::collections::HashSet<[u64; 2]> = wrapped.iter_history().collect();

        assert!(retained.contains(&[face_id, face_id]));
        assert!(retained.contains(&[edge_id, edge_id]));
        assert!(retained.contains(&[vertex_id, vertex_id]));
    }

    #[test]
    fn clean_history_keeps_all_unchanged_topology_kinds() {
        let source = Solid::cube(DVec3::ZERO, DVec3::splat(10.0));
        let source_edge = source.iter_edge().next().unwrap().id();
        let source_vertex = source.iter_vertex().next().unwrap().id();
        let result = source.clean().expect("valid cube clean");
        let history: Vec<[u64; 2]> = result.iter_history().collect();

        assert!(history.iter().any(|[post_id, source_id]| *post_id == source_edge && *source_id == source_edge),
            "clean must retain unchanged edge identity lineage");
        assert!(history.iter().any(|[post_id, source_id]| *post_id == source_vertex && *source_id == source_vertex),
            "clean must retain unchanged vertex identity lineage");
    }

    #[test]
    fn boolean_history_preserves_edge_and_vertex_ancestry_through_copy() {
        let left = Solid::cube(DVec3::ZERO, DVec3::splat(10.0));
        let right = Solid::cube(DVec3::new(5.0, 0.0, 0.0), DVec3::splat(10.0));
        let source_edge_ids: std::collections::HashSet<u64> = left.iter_edge().chain(right.iter_edge()).map(|edge| edge.id()).collect();
        let source_vertex_ids: std::collections::HashSet<u64> = left.iter_vertex().chain(right.iter_vertex()).map(|vertex| vertex.id()).collect();
        let result = (&left + &right).build().expect("overlapping cubes should fuse");
        let history: Vec<[u64; 2]> = result.iter_history().collect();
        let result_edge_ids: std::collections::HashSet<u64> = result.iter_edge().map(|edge| edge.id()).collect();
        let result_vertex_ids: std::collections::HashSet<u64> = result.iter_vertex().map(|vertex| vertex.id()).collect();

        assert!(history.iter().any(|[post_id, source_id]| result_edge_ids.contains(post_id) && source_edge_ids.contains(source_id)),
            "Boolean history must retain source-edge ancestry after the deep-copy stage");
        assert!(history.iter().any(|[post_id, source_id]| result_vertex_ids.contains(post_id) && source_vertex_ids.contains(source_id)),
            "Boolean history must retain source-vertex ancestry after the deep-copy stage");
    }

    #[test]
    fn fillet_history_contains_edge_descendants_not_only_faces() {
        let source = Solid::cube(DVec3::ZERO, DVec3::splat(10.0));
        let source_edge_ids: Vec<u64> = source.iter_edge().map(|edge| edge.id()).collect();
        let source_vertex_ids: Vec<u64> = source.iter_vertex().map(|vertex| vertex.id()).collect();
        assert!(source_edge_ids.len() >= 3);
        assert!(source_vertex_ids.len() >= 4);
        let selected = source.iter_edge().next().expect("box has edges");
        let result = source.fillet_edges(1.0, [selected]).expect("valid box fillet");
        let history: Vec<[u64; 2]> = result.iter_history().collect();
        let result_edge_ids: std::collections::HashSet<u64> = result.iter_edge().map(|edge| edge.id()).collect();
        let result_vertex_ids: std::collections::HashSet<u64> = result.iter_vertex().map(|vertex| vertex.id()).collect();

        // Unselected source edges and vertices survive and must be represented
        // by result IDs that really belong to the output B-Rep.
        assert!(history.iter().any(|[post_id, source_id]| result_edge_ids.contains(post_id) && source_edge_ids[1..].contains(source_id)),
            "builder history must include valid edge descendants, not only face descendants");
        assert!(history.iter().any(|[post_id, source_id]| result_vertex_ids.contains(post_id) && source_vertex_ids.contains(source_id)),
            "builder history must include valid vertex descendants, not only face and edge descendants");
        assert!(history.iter().all(|[post_id, _]| result_edge_ids.contains(post_id)
            || result_vertex_ids.contains(post_id)
            || result.iter_face().any(|face| face.id() == *post_id)),
            "every history result ID must belong to a face, edge or vertex in the output B-Rep");
    }
}
