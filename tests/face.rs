//! Integration tests for `Face::face`.
//!
//! Covers:
//! - each elementary surface kind: area against the closed-form value, and
//!   `Face::surface` reporting the surface back
//! - a full turn of a periodic parameter gives one closed face
//! - faces built this way sew into a solid
//! - an empty range and an invalid surface are `Error::Validation`

use cadrum::{Edge, Error, Face, Shell, Solid, Surface, SurfaceKind, Vertex, Wire};
use glam::DVec3;
use std::f64::consts::{FRAC_PI_2, FRAC_PI_4, PI, SQRT_2, TAU};

const REL: f64 = 1e-9;

fn assert_close(actual: f64, expected: f64, what: &str) {
	assert!((actual - expected).abs() <= REL * expected.abs().max(1.0), "{what}: {actual} vs {expected}");
}

fn at_origin(kind: SurfaceKind) -> Surface {
	Surface { origin: DVec3::ZERO, axis_z: DVec3::Z, axis_x: DVec3::X, kind }
}

// The rectangle `[0, u] x [0, v]` of a plane, counterclockwise about its normal.
fn rectangle(s: &Surface, u: f64, v: f64) -> Vec<Edge> {
	let (du, dv) = (s.axis_x * u, s.axis_z.cross(s.axis_x) * v);
	Edge::polygon(&[s.origin, s.origin + du, s.origin + du + dv, s.origin + dv]).unwrap()
}

// A circle about the Z axis at height `z`, counterclockwise about +Z when `ccw`.
fn ring(radius: f64, z: f64, ccw: bool) -> Edge {
	Edge::circle(radius, if ccw { DVec3::Z } else { DVec3::NEG_Z }).unwrap().translate(DVec3::Z * z)
}

// A square `[0, a]²` at height `z`, counterclockwise about +Z, with a clockwise bore of radius `r` at its center.
fn plate(a: f64, r: f64, z: f64) -> Vec<Edge> {
	let mut edges = rectangle(&Surface { origin: DVec3::Z * z, ..at_origin(SurfaceKind::Plane) }, a, a);
	edges.push(ring(r, z, false).translate(DVec3::new(a / 2.0, a / 2.0, 0.0)));
	edges
}

#[test]
fn plane_rectangle_reports_its_surface() {
	let s = Surface { origin: DVec3::new(1.0, 2.0, 3.0), axis_z: DVec3::Y, axis_x: DVec3::X, kind: SurfaceKind::Plane };
	let f = Face::face(&s, &rectangle(&s, 4.0, 2.5)).unwrap();
	assert_close(f.area(), 4.0 * 2.5, "area");
	let back = f.surface().expect("a plane");
	assert_eq!(back.kind, SurfaceKind::Plane);
	assert!((back.origin - s.origin).length() < 1e-9 && (back.axis_z - s.axis_z).length() < 1e-9 && (back.axis_x - s.axis_x).length() < 1e-9, "{back:?}");
}

#[test]
fn plane_with_a_hole() {
	assert_close(Face::face(&at_origin(SurfaceKind::Plane), &plate(4.0, 1.0, 0.0)).unwrap().area(), 16.0 - PI, "area");
}

#[test]
fn edges_may_run_either_way() {
	let p = [DVec3::ZERO, DVec3::X, DVec3::new(1.0, 1.0, 0.0), DVec3::Y];
	// the first and third edges run backwards along the loop
	let edges = [Edge::line(p[1], p[0]).unwrap(), Edge::line(p[1], p[2]).unwrap(), Edge::line(p[3], p[2]).unwrap(), Edge::line(p[3], p[0]).unwrap()];
	assert_close(Face::face(&at_origin(SurfaceKind::Plane), &edges).unwrap().area(), 1.0, "area");
}

#[test]
fn cylinder_patch_and_band() {
	let (r, h) = (2.0, 3.0);
	let p = |angle: f64, z: f64| DVec3::new(r * angle.cos(), r * angle.sin(), z);
	let patch = [Edge::arc_3pts(p(0.0, 0.0), p(FRAC_PI_4, 0.0), p(FRAC_PI_2, 0.0)).unwrap(), Edge::line(p(FRAC_PI_2, 0.0), p(FRAC_PI_2, h)).unwrap(), Edge::arc_3pts(p(FRAC_PI_2, h), p(FRAC_PI_4, h), p(0.0, h)).unwrap(), Edge::line(p(0.0, h), p(0.0, 0.0)).unwrap()];
	let s = at_origin(SurfaceKind::Cylinder { radius: r });
	let f = Face::face(&s, &patch).unwrap();
	assert_close(f.area(), FRAC_PI_2 * r * h, "patch");
	assert_eq!(f.surface().unwrap().kind, SurfaceKind::Cylinder { radius: r });
	// closed on its seam: a point on the far side projects onto the band itself
	let band = Face::face(&s, [&ring(r, 0.0, true), &ring(r, h, false)]).unwrap();
	assert_close(band.area(), TAU * r * h, "band");
	let (cp, _) = band.project(DVec3::new(-5.0, 0.0, 1.0));
	assert!((cp - DVec3::new(-r, 0.0, 1.0)).length() < 1e-6, "{cp:?}");
}

#[test]
fn cone_band_and_tip() {
	// at 45 degrees, heights 1..3 are radii 1..3 and a slant of 2 sqrt 2
	let kind = SurfaceKind::Cone { radius: 0.0, semi_angle: FRAC_PI_4 };
	let band = Face::face(&at_origin(kind), [&ring(1.0, 1.0, true), &ring(3.0, 3.0, false)]).unwrap();
	assert_close(band.area(), PI * (1.0 + 3.0) * 2.0 * SQRT_2, "band");
	assert_eq!(band.surface().unwrap().kind, kind);
	// a single ring closes at the apex
	let tip = Face::face(&at_origin(kind), [&ring(3.0, 3.0, false)]).unwrap();
	assert_close(tip.area(), PI * 3.0 * 3.0 * SQRT_2, "tip");
}

#[test]
fn sphere_whole_and_either_side_of_a_ring() {
	let (r, lat) = (3.0_f64, 1.0_f64);
	let s = at_origin(SurfaceKind::Sphere { radius: r });
	assert_close(Face::face(&s, []).unwrap().area(), 2.0 * TAU * r * r, "whole");
	assert_close(Face::face(&s, [&ring(r, 0.0, true)]).unwrap().area(), TAU * r * r, "hemisphere");
	let (rho, z) = (r * lat.cos(), r * lat.sin());
	let cap = Face::face(&s, [&ring(rho, z, true)]).unwrap();
	assert_close(cap.area(), TAU * r * r * (1.0 - lat.sin()), "cap");
	assert_eq!(cap.surface().unwrap().kind, SurfaceKind::Sphere { radius: r });
	assert_close(Face::face(&s, [&ring(rho, z, false)]).unwrap().area(), TAU * r * r * (1.0 + lat.sin()), "rest");
}

#[test]
fn torus_whole_and_either_half() {
	let (big, small) = (5.0, 1.0);
	let s = at_origin(SurfaceKind::Torus { major_radius: big, minor_radius: small });
	assert_close(Face::face(&s, []).unwrap().area(), 4.0 * PI * PI * big * small, "whole");
	// the top and bottom circles of the tube split it into an inner and an outer half
	let inner = Face::face(&s, [&ring(big, small, true), &ring(big, -small, false)]).unwrap();
	assert_close(inner.area(), TAU * small * (PI * big - 2.0 * small), "inner");
	let outer = Face::face(&s, [&ring(big, small, false), &ring(big, -small, true)]).unwrap();
	assert_close(outer.area(), TAU * small * (PI * big + 2.0 * small), "outer");
	assert_eq!(outer.surface().unwrap().kind, SurfaceKind::Torus { major_radius: big, minor_radius: small });
}

#[test]
fn six_plane_rectangles_sew_into_a_box() {
	let (a, b, c) = (2.0, 3.0, 4.0);
	let face = |origin: DVec3, axis_z: DVec3, axis_x: DVec3, u: f64, v: f64| {
		let s = Surface { origin, axis_z, axis_x, kind: SurfaceKind::Plane };
		Face::face(&s, &rectangle(&s, u, v)).unwrap()
	};
	// The frame is right-handed, so `v` runs along axis_z x axis_x: -Y x X = +Z.
	let faces = [face(DVec3::ZERO, DVec3::Z, DVec3::X, a, b), face(DVec3::new(0.0, 0.0, c), DVec3::Z, DVec3::X, a, b), face(DVec3::ZERO, DVec3::NEG_Y, DVec3::X, a, c), face(DVec3::new(0.0, b, 0.0), DVec3::NEG_Y, DVec3::X, a, c), face(DVec3::ZERO, DVec3::X, DVec3::Y, b, c), face(DVec3::new(a, 0.0, 0.0), DVec3::X, DVec3::Y, b, c)];
	let solid = Solid::sew(faces.iter(), 1.0e-6).expect("six rectangles close a shell");
	assert_close(solid.volume().abs(), a * b * c, "volume");
}

#[test]
fn plates_and_a_bore_sew_into_a_block() {
	let (a, r, h) = (4.0, 1.0, 2.0);
	let side = |origin: DVec3, axis_z: DVec3, axis_x: DVec3| {
		let s = Surface { origin, axis_z, axis_x, kind: SurfaceKind::Plane };
		Face::face(&s, &rectangle(&s, a, h)).unwrap()
	};
	let plane = |z: f64| Surface { origin: DVec3::Z * z, ..at_origin(SurfaceKind::Plane) };
	let bore = Surface { origin: DVec3::new(a / 2.0, a / 2.0, 0.0), ..at_origin(SurfaceKind::Cylinder { radius: r }) };
	let center = DVec3::new(a / 2.0, a / 2.0, 0.0);
	let faces = [Face::face(&plane(0.0), &plate(a, r, 0.0)).unwrap(), Face::face(&plane(h), &plate(a, r, h)).unwrap(), side(DVec3::ZERO, DVec3::NEG_Y, DVec3::X), side(DVec3::new(0.0, a, 0.0), DVec3::NEG_Y, DVec3::X), side(DVec3::ZERO, DVec3::X, DVec3::Y), side(DVec3::new(a, 0.0, 0.0), DVec3::X, DVec3::Y), Face::face(&bore, [&ring(r, 0.0, true).translate(center), &ring(r, h, false).translate(center)]).unwrap()];
	let solid = Solid::sew(faces.iter(), 1.0e-6).expect("the plates, sides and bore close a shell");
	assert_close(solid.volume().abs(), (a * a - PI * r * r) * h, "volume");
}

#[test]
fn cube_sews_from_twelve_lines() {
	let corner = |i: usize| DVec3::new((i & 1) as f64, ((i >> 1) & 1) as f64, ((i >> 2) & 1) as f64);
	let edges: Vec<Edge> = [(0, 1), (2, 3), (4, 5), (6, 7), (0, 2), (1, 3), (4, 6), (5, 7), (0, 4), (1, 5), (2, 6), (3, 7)].iter().map(|&(a, b)| Edge::line(corner(a), corner(b)).unwrap()).collect();
	let plane = |origin: DVec3, axis_z: DVec3| Surface { origin, axis_z, axis_x: if axis_z.x == 0.0 { DVec3::X } else { DVec3::Y }, kind: SurfaceKind::Plane };
	// each loop winds counterclockwise about its outward normal, so some edges run against it
	let sides = [(plane(DVec3::ZERO, DVec3::NEG_Z), [4, 1, 5, 0]), (plane(DVec3::Z, DVec3::Z), [2, 7, 3, 6]), (plane(DVec3::ZERO, DVec3::NEG_Y), [0, 9, 2, 8]), (plane(DVec3::Y, DVec3::Y), [10, 3, 11, 1]), (plane(DVec3::ZERO, DVec3::NEG_X), [8, 6, 10, 4]), (plane(DVec3::X, DVec3::X), [5, 11, 7, 9])];
	let faces: Vec<Face> = sides.iter().map(|(s, ids)| Face::face(s, ids.iter().map(|&i| &edges[i])).unwrap()).collect();
	let solid = Solid::sew(faces.iter(), 1.0e-6).unwrap();
	assert_close(solid.volume().abs(), 1.0, "volume");
	assert_eq!(solid.iter_edge().count(), 12);
}

#[test]
fn bad_profiles_are_validation_errors() {
	let s = at_origin(SurfaceKind::Plane);
	let lifted = rectangle(&Surface { origin: DVec3::Z, ..s }, 1.0, 1.0);
	let clockwise = Edge::polygon(&[DVec3::ZERO, DVec3::Y, DVec3::new(1.0, 1.0, 0.0), DVec3::X]).unwrap();
	let open = Edge::polygon(&[DVec3::ZERO, DVec3::X, DVec3::Y]).unwrap()[..2].to_vec();
	let mut hole_ccw = plate(4.0, 1.0, 0.0);
	*hole_ccw.last_mut().unwrap() = ring(1.0, 0.0, true).translate(DVec3::new(2.0, 2.0, 0.0));
	let mut hole_outside = plate(4.0, 1.0, 0.0);
	*hole_outside.last_mut().unwrap() = ring(1.0, 0.0, false).translate(DVec3::new(10.0, 0.0, 0.0));
	for (what, profile) in [("off the surface", lifted), ("empty on a plane", vec![]), ("open", open), ("clockwise", clockwise), ("hole counterclockwise", hole_ccw), ("hole outside", hole_outside)] {
		assert!(matches!(Face::face(&s, &profile), Err(Error::Validation(_))), "{what}");
	}
}

#[test]
fn surfaces_occt_cannot_build_are_validation_errors() {
	for kind in [SurfaceKind::Cylinder { radius: 0.0 }, SurfaceKind::Cylinder { radius: -1.0 }, SurfaceKind::Cone { radius: 0.0, semi_angle: 0.0 }, SurfaceKind::Sphere { radius: 0.0 }, SurfaceKind::Torus { major_radius: 5.0, minor_radius: 0.0 }] {
		assert!(matches!(Face::face(&at_origin(kind), []), Err(Error::Validation(_))), "{kind:?}");
	}
}


#[test]
fn exact_nurbs_surface_face_constructs_with_boundary() {
    let poles = [DVec3::ZERO, DVec3::Y, DVec3::X, DVec3::new(1.0,1.0,0.25)];
    let boundary = Edge::polygon(&[poles[0],poles[2],poles[3],poles[1]]).unwrap();
    let face = Face::nurbs_surface(&poles,&[],2,2,&[0.0,1.0],&[2,2],&[0.0,1.0],&[2,2],1,1,false,false,&boundary).unwrap();
    assert!(face.area() > 1.0);
    assert_eq!(face.iter_edge().count(),4);
    assert!(face.surface().is_none());
    let basis = face.nurbs_surface_data().expect("exact NURBS surface basis");
    assert_eq!((basis.nu, basis.nv), (2, 2));
    assert_eq!((basis.u_degree, basis.v_degree), (1, 1));
    assert_eq!(basis.control_points.as_slice(), &poles);
    assert_eq!(basis.u_knots, vec![0.0, 1.0]);
    assert_eq!(basis.v_knots, vec![0.0, 1.0]);
    assert_eq!(basis.u_multiplicities, vec![2, 2]);
    assert_eq!(basis.v_multiplicities, vec![2, 2]);
    assert!((basis.u_trim[1] - basis.u_trim[0]).abs() > 0.0);
    assert!((basis.v_trim[1] - basis.v_trim[0]).abs() > 0.0);
    let shell = cadrum::Shell::sew([&face], 1.0e-7).unwrap();
    let mut bytes = Vec::new();
    cadrum::Shell::write_brep([&shell], &mut bytes).unwrap();
    let mut input = std::io::Cursor::new(bytes);
    let restored = Face::read_brep(&mut input).unwrap();
    let restored_basis = restored[0].nurbs_surface_data().expect("NURBS surface survives BREP");
    assert_eq!((restored_basis.nu, restored_basis.nv), (2, 2));
    assert_eq!(restored_basis.control_points.as_slice(), &poles);

}

#[test]
fn exact_nurbs_surface_rejects_invalid_basis() {
    let poles=[DVec3::ZERO,DVec3::Y,DVec3::X,DVec3::ONE];
    let boundary=Edge::polygon(&[poles[0],poles[2],poles[3],poles[1]]).unwrap();
    assert!(Face::nurbs_surface(&poles,&[],2,2,&[0.0,1.0],&[1,2],&[0.0,1.0],&[2,2],1,1,false,false,&boundary).is_err());
}


#[test]
fn open_faces_can_be_sewn_into_a_valid_shell() {
    let s = at_origin(SurfaceKind::Plane);
    let f = Face::face(&s, &rectangle(&s, 2.0, 1.0)).unwrap();
    let shell = cadrum::Shell::sew([&f], 1.0e-7).expect("one open face is a valid shell");
    assert!(shell.is_valid());
    assert_eq!(shell.iter_face().count(), 1);
    assert_ne!(shell.id(), 0);
    let cloned = shell.clone();
    assert_eq!(cloned.iter_face().count(), 1);
}


#[test]
fn open_shell_brep_round_trip_retains_exact_topology() {
    let surface = at_origin(SurfaceKind::Plane);
    let face = Face::face(&surface, &rectangle(&surface, 2.0, 1.0)).unwrap();
    let shell = Shell::sew([&face], 1.0e-7).unwrap();

    let mut bytes = Vec::new();
    Shell::write_brep([&shell], &mut bytes).unwrap();
    let mut cursor = std::io::Cursor::new(bytes);
    let restored = Shell::read_brep(&mut cursor).unwrap();

    assert_eq!(restored.len(), 1);
    assert!(restored[0].is_valid());
    assert_eq!(restored[0].iter_face().count(), 1);
    assert_eq!(restored[0].iter_face().next().unwrap().iter_edge().count(), 4);
}


#[test]
fn brep_subshape_readers_recover_faces_wires_edges_and_vertices() {
    let surface = at_origin(SurfaceKind::Plane);
    let face = Face::face(&surface, &rectangle(&surface, 2.0, 1.0)).unwrap();
    let shell = Shell::sew([&face], 1.0e-7).unwrap();
    let mut bytes = Vec::new();
    Shell::write_brep([&shell], &mut bytes).unwrap();

    let mut input = std::io::Cursor::new(bytes.clone());
    let faces = Face::read_brep(&mut input).unwrap();
    assert_eq!(faces.len(), 1);
    assert!((faces[0].area() - 2.0).abs() < 1.0e-8);

    let mut input = std::io::Cursor::new(bytes.clone());
    let edges = Edge::read_brep(&mut input).unwrap();
    assert_eq!(edges.len(), 4);

    let mut input = std::io::Cursor::new(bytes.clone());
    let wires = Wire::read_brep(&mut input).unwrap();
    assert_eq!(wires.len(), 1);
    assert!(wires[0].is_valid());
    assert_eq!(wires[0].iter_edge().count(), 4);

    let mut edge_input = std::io::Cursor::new(bytes.clone());
    let edges = Edge::read_brep(&mut edge_input).unwrap();
    let mut input = std::io::Cursor::new(bytes);
    let vertices = Vertex::read_brep(&mut input).unwrap();
    assert_eq!(vertices.len(), 4);
    assert_eq!(vertices.iter().map(|v| v.id()).collect::<std::collections::HashSet<_>>().len(), 4);
    assert!(vertices.iter().any(|v| v.point().distance(glam::DVec3::ZERO) < 1.0e-8));
    for vertex in &vertices {
        assert!(vertex.tolerance().is_finite() && vertex.tolerance() > 0.0);
        assert!(edges.iter().filter_map(|edge| vertex.parameter_on_edge(edge)).any(|p| p.is_finite()),
            "each vertex must retain a parameter on at least one incident edge");
    }
}


#[test]
fn generic_shape_reader_preserves_compound_child_hierarchy() {
    let surface = at_origin(SurfaceKind::Plane);
    let face = Face::face(&surface, &rectangle(&surface, 2.0, 1.0)).unwrap();
    let shell = Shell::sew([&face], 1.0e-7).unwrap();
    let mut bytes = Vec::new();
    Shell::write_brep([&shell], &mut bytes).unwrap();

    let mut input = std::io::Cursor::new(bytes);
    let root = cadrum::Shape::read_brep(&mut input).unwrap();
    assert_eq!(root.kind(), cadrum::ShapeKind::Compound);
    assert!(root.is_valid());
    let shells = root.children();
    assert_eq!(shells.len(), 1);
    assert_eq!(shells[0].kind(), cadrum::ShapeKind::Shell);
    let faces = shells[0].children();
    assert_eq!(faces.len(), 1);
    assert_eq!(faces[0].kind(), cadrum::ShapeKind::Face);
    let typed_face = faces[0].try_as_face().unwrap();
    assert!((typed_face.area() - 2.0).abs() < 1.0e-8);
    let wires = faces[0].children();
    assert_eq!(wires.len(), 1);
    assert_eq!(wires[0].kind(), cadrum::ShapeKind::Wire);
    assert_eq!(wires[0].try_as_wire().unwrap().iter_edge().count(), 4);
    let edges = wires[0].children();
    assert_eq!(edges.len(), 4);
    assert!(edges.iter().all(|edge| edge.kind() == cadrum::ShapeKind::Edge));
    assert!(edges.iter().all(|edge| edge.is_valid()));
    assert!(edges[0].try_as_edge().is_ok());
    let vertices = edges[0].children();
    assert_eq!(vertices.len(), 2);
    assert!(vertices.iter().all(|vertex| vertex.kind() == cadrum::ShapeKind::Vertex));
    assert!(vertices.iter().all(|vertex| vertex.try_as_vertex().unwrap().point().is_finite()));
    let mut restored = Vec::new();
    root.write_brep(&mut restored).unwrap();
    let mut round_trip = std::io::Cursor::new(restored);
    let restored_root = cadrum::Shape::read_brep(&mut round_trip).unwrap();
    assert_eq!(restored_root.kind(), cadrum::ShapeKind::Compound);
    assert_eq!(restored_root.children().len(), 1);
}


#[test]
fn generic_root_round_trip_handles_solid_and_shell_roots() {
    let solid = Solid::cube(DVec3::ZERO, DVec3::splat(2.0));
    let generic_solid = cadrum::Shape::from_solid(&solid);
    assert_eq!(generic_solid.kind(), cadrum::ShapeKind::Solid);
    assert!(generic_solid.try_as_solid().unwrap().is_valid());
    let mut solid_bytes = Vec::new();
    generic_solid.write_brep(&mut solid_bytes).unwrap();
    let mut solid_input = std::io::Cursor::new(solid_bytes);
    let restored_solids = Solid::read_brep(&mut solid_input).unwrap();
    assert_eq!(restored_solids.len(), 1);
    assert!(restored_solids[0].is_valid());

    let surface = at_origin(SurfaceKind::Plane);
    let face = Face::face(&surface, &rectangle(&surface, 2.0, 1.0)).unwrap();
    let shell = Shell::sew([&face], 1.0e-7).unwrap();
    let generic_shell = cadrum::Shape::from_shell(&shell);
    assert_eq!(generic_shell.kind(), cadrum::ShapeKind::Shell);
    assert!(generic_shell.try_as_shell().unwrap().is_valid());
    let mut shell_bytes = Vec::new();
    generic_shell.write_brep(&mut shell_bytes).unwrap();
    let mut shell_input = std::io::Cursor::new(shell_bytes);
    let restored_shells = Shell::read_brep(&mut shell_input).unwrap();
    assert_eq!(restored_shells.len(), 1);
    assert!(restored_shells[0].is_valid());

    // Every topology level can be promoted without rebuilding the OCCT shape.
    let generic_face = cadrum::Shape::from_face(&face);
    assert_eq!(generic_face.kind(), cadrum::ShapeKind::Face);
    assert_eq!(generic_face.id(), face.id());
    assert_eq!(generic_face.orientation(), cadrum::ShapeOrientation::Forward);
    assert_eq!(generic_face.location(), glam::DMat4::IDENTITY);
    assert!(generic_face.try_as_face().unwrap().is_valid());

    let generic_wire = generic_face.children().into_iter().next().unwrap();
    assert_eq!(generic_wire.kind(), cadrum::ShapeKind::Wire);
    let typed_wire = generic_wire.try_as_wire().unwrap();
    let generic_wire_root = cadrum::Shape::from_wire(&typed_wire);
    assert_eq!(generic_wire_root.id(), generic_wire.id());

    let generic_edge = generic_wire.children().into_iter().next().unwrap();
    let typed_edge = generic_edge.try_as_edge().unwrap();
    let generic_edge_root = cadrum::Shape::from_edge(&typed_edge);
    assert_eq!(generic_edge_root.id(), generic_edge.id());

    let translated_edge = typed_edge.shallow().translate(DVec3::new(3.0, -2.0, 5.0));
    let translated_root = cadrum::Shape::from_edge(&translated_edge);
    let translated_origin = translated_root.location().transform_point3(DVec3::ZERO);
    assert!((translated_origin - DVec3::new(3.0, -2.0, 5.0)).length() < 1.0e-9);

    let generic_vertex = generic_edge.children().into_iter().next().unwrap();
    let typed_vertex = generic_vertex.try_as_vertex().unwrap();
    let generic_vertex_root = cadrum::Shape::from_vertex(&typed_vertex);
    assert_eq!(generic_vertex_root.id(), generic_vertex.id());

    // Generic BREP I/O must preserve a standalone root of every topology kind,
    // not silently wrap it in a compound or coerce it to a solid.
    let round_trip = |root: &cadrum::Shape, expected: cadrum::ShapeKind| {
        let mut bytes = Vec::new();
        root.write_brep(&mut bytes).unwrap();
        let mut cursor = std::io::Cursor::new(bytes);
        let restored = cadrum::Shape::read_brep(&mut cursor).unwrap();
        assert_eq!(restored.kind(), expected);
        assert!(restored.is_valid());
        restored
    };
    for (root, kind) in [
        (&generic_face, cadrum::ShapeKind::Face),
        (&generic_wire_root, cadrum::ShapeKind::Wire),
        (&generic_edge_root, cadrum::ShapeKind::Edge),
        (&generic_vertex_root, cadrum::ShapeKind::Vertex),
    ] {
        let restored = round_trip(root, kind);
        assert_eq!(restored.kind(), kind);
    }
}

#[test]
fn face_edge_pcurve_sampling_returns_uv_geometry() {
    let radius = 2.0;
    let surface = at_origin(SurfaceKind::Cylinder { radius });
    let lower = ring(radius, 0.0, true);
    let upper = ring(radius, 3.0, false);
    let face = Face::face(&surface, [&lower, &upper]).unwrap();
    let curves = face.pcurves_for_edge(&lower, 17).unwrap();
    let unrelated = Edge::line(DVec3::new(10.0, 0.0, 0.0), DVec3::new(11.0, 0.0, 0.0)).unwrap();
    assert!(face.pcurves_for_edge(&unrelated, 17).is_err(), "reject edges not incident to the face");
    let moved_same_geometry = lower.shallow().translate(DVec3::X);
    assert_eq!(moved_same_geometry.id(), lower.id(), "rigid placement retains the underlying TShape");
    assert!(face.pcurves_for_edge(&moved_same_geometry, 17).is_err(),
        "same TShape at a different location is not the face's incident edge");
    assert_eq!(curves.len(), 1, "a non-seam boundary edge has one p-curve");
    let curve = &curves[0];
    assert_eq!(curve.points.len(), 17);
    assert!(curve.first.is_finite() && curve.last.is_finite() && curve.last > curve.first);
    assert!(curve.points.iter().all(|p| p.is_finite()));
    assert!(curve.nurbs_found, "bounded line/circle p-curves should expose an exact NURBS basis");
    assert!(curve.degree > 0);
    assert!(curve.control_points.len() >= 2);
    assert_eq!(curve.knots.len(), curve.multiplicities.len());
    assert!(curve.control_points.iter().all(|p| p.is_finite()));
    assert!(curve.knots.iter().all(|k| k.is_finite()));
    assert!(curve.basis_first.is_finite() && curve.basis_last.is_finite()
        && curve.basis_last > curve.basis_first);
    assert!(curve.weights.is_empty() || curve.weights.len() == curve.control_points.len());
    let uv_delta = curve.points.last().unwrap() - curve.points.first().unwrap();
    assert!((uv_delta.x.abs() - TAU).abs() < 1e-6 && uv_delta.y.abs() < 1e-6,
        "a full circular edge on a cylinder spans one U period in UV space: {uv_delta:?}");

    let seam = face.iter_edge().find(|edge| edge.is_seam_on(&face))
        .expect("a full cylindrical band has a seam edge");
    let seam_curves = face.pcurves_for_edge(seam, 17).unwrap();
    assert_eq!(seam_curves.len(), 2, "a seam edge must retain both p-curves");
    assert!(seam_curves.iter().all(|curve| curve.points.len() == 17));
    assert!(seam_curves.iter().all(|curve| curve.points.iter().all(|p| p.is_finite())));
    assert!(seam_curves.iter().all(|curve| curve.nurbs_found
        && curve.degree > 0 && curve.control_points.len() >= 2),
        "both seam representations must retain their exact NURBS bases");
}


#[test]
fn planar_circle_pcurve_converts_to_exact_rational_nurbs() {
    let plane = at_origin(SurfaceKind::Plane);
    let circle = Edge::circle(2.0, DVec3::Z).unwrap();
    let face = Face::face(&plane, [&circle]).unwrap();
    let curves = face.pcurves_for_edge(&circle, 33).unwrap();
    assert_eq!(curves.len(), 1);
    let curve = &curves[0];
    assert!(curve.nurbs_found);
    assert!(curve.rational, "a circular p-curve must remain rational");
    assert!(curve.degree >= 2);
    assert!(!curve.weights.is_empty());
    assert_eq!(curve.weights.len(), curve.control_points.len());
    assert!(curve.weights.iter().all(|weight| weight.is_finite() && *weight > 0.0));
    assert_eq!(curve.knots.len(), curve.multiplicities.len());
    assert!(curve.control_points.iter().all(|point| point.is_finite()));
    assert!(curve.points.iter().all(|point| point.is_finite()));
}
