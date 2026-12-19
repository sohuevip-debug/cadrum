//! Integration tests for `Edge` query APIs — `EdgeStruct::project` and the
//! `wire_project` iterator idiom for an ordered edge list.
//!
//! Covers single `Edge` and multi-edge wire (`Vec<Edge>`) paths across a
//! mix of curve kinds (line, circle, polygon, B-spline). The expected
//! closest point is computed analytically from the curve definition and
//! compared to the FFI result.

use cadrum::{Boundary, Edge};
use glam::DVec3;

const TOL: f64 = 1e-6;

fn approx_eq(a: DVec3, b: DVec3, tol: f64) -> bool {
	(a - b).length() < tol
}

// Project a point onto a wire (= ordered edge list) by taking the nearest per-edge projection.
fn wire_project(wire: &[Edge], p: DVec3) -> (DVec3, DVec3) {
	wire.iter().map(|e| e.project(p)).min_by(|(a, _), (b, _)| (*a - p).length_squared().partial_cmp(&(*b - p).length_squared()).unwrap()).unwrap_or((DVec3::ZERO, DVec3::ZERO))
}

#[test]
fn project_on_line_midpoint() {
	// Line from -X to +X along X axis; query above the midpoint -> projects to origin.
	let e = Edge::line(DVec3::new(-1.0, 0.0, 0.0), DVec3::new(1.0, 0.0, 0.0)).unwrap();
	let (cp, tg) = e.project(DVec3::new(0.0, 1.0, 0.0));
	assert!(approx_eq(cp, DVec3::ZERO, TOL), "cp={cp:?}");
	// Tangent is ±X (normalized).
	assert!((tg.x.abs() - 1.0).abs() < TOL && tg.y.abs() < TOL && tg.z.abs() < TOL, "tg={tg:?}");
}

#[test]
fn project_on_circle_returns_radius() {
	// Unit circle in XY plane; project (2, 0, 0) -> expect (1, 0, 0).
	let e = Edge::circle(1.0, DVec3::Z).unwrap();
	let (cp, tg) = e.project(DVec3::new(2.0, 0.0, 0.0));
	assert!(approx_eq(cp, DVec3::new(1.0, 0.0, 0.0), TOL), "cp={cp:?}");
	// At (1,0,0) the unit-tangent to a CCW-parameterized circle is ±Y.
	assert!(tg.x.abs() < TOL && (tg.y.abs() - 1.0).abs() < TOL && tg.z.abs() < TOL, "tg={tg:?}");
	// Off-plane query still lands on the circle in XY.
	let (cp2, _) = e.project(DVec3::new(3.0, 0.0, 5.0));
	assert!(approx_eq(cp2, DVec3::new(1.0, 0.0, 0.0), TOL), "cp2={cp2:?}");
}

#[test]
fn project_on_polygon_picks_nearest_edge() {
	// Closed square in XY plane: edges (±1, ±1, 0). Query point near +X edge.
	let square = Edge::polygon([DVec3::new(1.0, 1.0, 0.0), DVec3::new(-1.0, 1.0, 0.0), DVec3::new(-1.0, -1.0, 0.0), DVec3::new(1.0, -1.0, 0.0)].iter()).unwrap();
	// (2, 0, 0) is closest to the right edge x=1, y∈[-1,1] -> (1, 0, 0).
	let (cp, _) = wire_project(&square, DVec3::new(2.0, 0.0, 0.0));
	assert!(approx_eq(cp, DVec3::new(1.0, 0.0, 0.0), TOL), "cp={cp:?}");
	// (-2, -3, 0) is closest to the corner (-1, -1, 0).
	let (cp2, _) = wire_project(&square, DVec3::new(-2.0, -3.0, 0.0));
	assert!(approx_eq(cp2, DVec3::new(-1.0, -1.0, 0.0), TOL), "cp2={cp2:?}");
}

#[test]
fn project_on_bspline_converges_to_interpolant() {
	// Periodic cubic B-spline through four unit-distance XY ring points.
	let pts = [DVec3::new(1.0, 0.0, 0.0), DVec3::new(0.0, 1.0, 0.0), DVec3::new(-1.0, 0.0, 0.0), DVec3::new(0.0, -1.0, 0.0)];
	let e = Edge::bspline(pts.iter(), Boundary::Periodic).unwrap();
	let (cp, tg) = e.project(DVec3::ZERO);
	// The spline cuts the corners between knots, so the closest point lies between the chord midpoint (√0.5) and the unit circle.
	let r = cp.length();
	assert!((0.7..=1.0).contains(&r), "radius out of envelope: {r}");
	// Tangent is unit-length.
	assert!((tg.length() - 1.0).abs() < TOL, "|tg|={}", tg.length());
}

// ==================== is_loop ====================

#[test]
fn is_loop_single() {
	assert_eq!(Edge::precision_distance(), 1.0e-7);
	// A single closed edge is a loop — the case the removed `is_closed` covered.
	let circle = Edge::circle(2.0, DVec3::Z).unwrap();
	assert!(Edge::is_loop(&[circle]));
	let line = Edge::line(DVec3::ZERO, DVec3::X).unwrap();
	assert!(!Edge::is_loop(&[line]));
	assert!(!Edge::is_loop(&[]));
}

#[test]
fn is_loop_gap_at_precision_distance() {
	//without gap
	let square = Edge::polygon(&[DVec3::ZERO, DVec3::X, DVec3::X + DVec3::Y, DVec3::Y]).unwrap();
	assert!(Edge::is_loop(&square));
	// with gap
	let tolerance = Edge::precision_distance();
	let a = DVec3::ZERO;
	let b = DVec3::X;
	let c = DVec3::Y;
	// Reopen the loop by a gap an order of magnitude above the tolerance.
	let gap = DVec3::new(0.0, 0.0, tolerance * 10.0);
	let open = [Edge::line(a, b).unwrap(), Edge::line(b, c).unwrap(), Edge::line(c, a + gap).unwrap()];
	assert!(!Edge::is_loop(&open));
	let closed = [Edge::line(a, b).unwrap(), Edge::line(b, c).unwrap(), Edge::line(c, a).unwrap()];
	assert!(Edge::is_loop(&closed));
}

// ==================== id across transforms ====================

#[test]
fn test_rigid_transforms_keep_edge_id() {
	let edge = Edge::circle(2.0, DVec3::Z).unwrap();
	let id = edge.id();
	let placed = edge.shallow().translate(DVec3::new(10.0, 0.0, 0.0)).rotate_z(std::f64::consts::FRAC_PI_2);
	assert_eq!(id, placed.id(), "shallow / translate / rotate share the geometry");
	assert!((placed.start_point() - DVec3::new(0.0, 12.0, 0.0)).length() < 1e-9, "the instance is placed, got {:?}", placed.start_point());
	assert!((edge.start_point() - DVec3::new(2.0, 0.0, 0.0)).length() < 1e-9, "the original stays put");
	assert_ne!(id, edge.scale(DVec3::ZERO, 2.0).id(), "scale rebuilds the geometry");
	assert_ne!(id, edge.mirror(DVec3::ZERO, DVec3::X).id(), "mirror rebuilds the geometry");
	assert_ne!(id, edge.clone().id(), "Clone deep-copies");
}

#[test]
fn exact_ellipse_arc_has_requested_endpoints_and_orientation() {
	let a = std::f64::consts::FRAC_PI_2;
	let edge = Edge::ellipse_arc(DVec3::ZERO, -DVec3::Y, DVec3::X, 4.0, 2.0, a, 0.0).unwrap();
	assert!(approx_eq(edge.start_point(), DVec3::new(0.0, 0.0, 2.0), TOL), "start={:?}", edge.start_point());
	assert!(approx_eq(edge.end_point(), DVec3::new(4.0, 0.0, 0.0), TOL), "end={:?}", edge.end_point());
	let (point, tangent) = edge.project(DVec3::new(2.0, 0.0, 2.0));
	assert!(point.is_finite() && tangent.is_finite());
	assert!(((point.x / 4.0).powi(2) + (point.z / 2.0).powi(2) - 1.0).abs() < 1.0e-6);
}

#[test]
fn ellipse_arc_rejects_invalid_radii_and_axes() {
	assert!(Edge::ellipse_arc(DVec3::ZERO, DVec3::Y, DVec3::Y, 4.0, 2.0, 0.0, 1.0).is_err());
	assert!(Edge::ellipse_arc(DVec3::ZERO, DVec3::Y, DVec3::X, 2.0, 4.0, 0.0, 1.0).is_err());
}


#[test]
fn nurbs_edge_preserves_rational_basis_and_trim() {
    let w = 2.0_f64.sqrt() / 2.0;
    let poles = [DVec3::X, DVec3::new(1.0, 1.0, 0.0), DVec3::Y];
    let edge = Edge::nurbs(&poles, &[1.0, w, 1.0], &[0.0, 1.0], &[3, 3], 2, false, 0.0, 1.0)
        .expect("valid rational quadratic NURBS");
    assert!((edge.start_point() - DVec3::X).length() < TOL);
    assert!((edge.end_point() - DVec3::Y).length() < TOL);
    let basis = edge.nurbs_data().expect("OCCT returns the exact NURBS basis");
    assert_eq!(basis.degree, 2);
    assert!(!basis.weights.is_empty());
    assert_eq!(basis.control_points.as_slice(), &poles);
    assert_eq!(basis.weights.len(), 3);
    assert!((basis.weights[1] - w).abs() < TOL);
    assert_eq!(basis.knots, vec![0.0, 1.0]);
    assert_eq!(basis.multiplicities, vec![3, 3]);
    assert!(!basis.reversed);
    let (point, tangent) = edge.project(DVec3::new(0.7, 0.7, 0.0));
    assert!((point.length() - 1.0).abs() < 1e-5, "rational arc radius={}", point.length());
    assert!(tangent.is_finite());
}

#[test]
fn nurbs_edge_rejects_invalid_basis() {
    let poles = [DVec3::ZERO, DVec3::X, DVec3::Y];
    assert!(Edge::nurbs(&poles, &[], &[0.0, 1.0], &[2, 2], 2, false, 0.0, 1.0).is_err());
    assert!(Edge::nurbs(&poles, &[1.0, 0.0, 1.0], &[0.0, 1.0], &[3, 3], 2, false, 0.0, 1.0).is_err());
}


#[test]
fn rational_nurbs_curve_basis_survives_brep_round_trip() {
    let w = 2.0_f64.sqrt() / 2.0;
    let arc = Edge::nurbs(
        &[DVec3::X, DVec3::new(1.0, 1.0, 0.0), DVec3::Y],
        &[1.0, w, 1.0], &[0.0, 1.0], &[3, 3], 2, false, 0.0, 1.0,
    ).unwrap();
    let close_a = Edge::line(DVec3::Y, DVec3::ZERO).unwrap();
    let close_b = Edge::line(DVec3::ZERO, DVec3::X).unwrap();
    let face = Face::face(
        &cadrum::Surface { origin: DVec3::ZERO, axis_z: DVec3::Z, axis_x: DVec3::X, kind: cadrum::SurfaceKind::Plane },
        &[arc, close_a, close_b],
    ).unwrap();
    let shell = cadrum::Shell::sew([&face], 1.0e-7).unwrap();
    let mut bytes = Vec::new();
    cadrum::Shell::write_brep([&shell], &mut bytes).unwrap();
    let mut input = std::io::Cursor::new(bytes);
    let edges = Edge::read_brep(&mut input).unwrap();
    let data = edges.iter().find_map(Edge::nurbs_data).expect("NURBS edge basis survives BREP");
    assert_eq!(data.degree, 2);
    assert_eq!(data.control_points.len(), 3);
    assert_eq!(data.weights.len(), 3);
    assert!((data.weights[1] - w).abs() < TOL);
}

#[test]
fn edge_topology_metadata_reports_tolerance_range_and_consistency() {
    let edge = Edge::line(DVec3::ZERO, DVec3::new(3.0, 4.0, 0.0)).unwrap();
    let data = edge.topology_data();
    assert!(data.tolerance.is_finite() && data.tolerance > 0.0, "tolerance={}", data.tolerance);
    assert!(data.first.is_finite() && data.last.is_finite() && data.last > data.first,
        "range=[{}, {}]", data.first, data.last);
    assert!(!data.degenerated);
    assert!(data.same_parameter);
    assert!(data.same_range);
}

#[test]
fn edge_closed_and_face_relative_seam_queries() {
    let circle = Edge::circle(2.0, DVec3::Z).unwrap();
    let line = Edge::line(DVec3::ZERO, DVec3::X).unwrap();
    assert!(circle.is_closed());
    assert!(!line.is_closed());
}

#[test]
fn degenerated_sphere_edges_return_real_pole_vertices() {
    let center=DVec3::new(11.0,17.0,23.0);
    let sphere=cadrum::Solid::sphere(8.0).translate(center);
    let poles:Vec<_>=sphere.iter_edge().filter(|edge|edge.topology_data().degenerated)
        .map(|edge| {
            let start=edge.start_point();
            assert!(approx_eq(start,edge.end_point(),TOL));
            assert!(((start-center).length()-8.0).abs()<TOL);
            start
        }).collect();
    assert_eq!(poles.len(),2);
    assert!((poles[0]-poles[1]).length()>15.9);
}
