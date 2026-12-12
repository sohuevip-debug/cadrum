use cadrum::{DVec3, Solid};

#[test]
fn exact_hlr_returns_native_visible_and_outline_edges() {
    let solid = Solid::cube(DVec3::ZERO, DVec3::splat(10.0));
    let result = solid.hidden_line_removal(
        DVec3::ZERO,
        DVec3::new(0.0, 0.0, 1.0),
        DVec3::new(1.0, 0.0, 0.0),
        1.0e-6,
    ).expect("OCCT exact HLR should succeed for a box");
    assert!(!result.visible_edges.is_empty());
    assert!(!result.outline_edges.is_empty());
}

#[test]
fn exact_hlr_rejects_parallel_view_and_right_vectors() {
    let solid = Solid::cube(DVec3::ZERO, DVec3::splat(10.0));
    let result = solid.hidden_line_removal(
        DVec3::ZERO,
        DVec3::new(0.0, 0.0, 1.0),
        DVec3::new(0.0, 0.0, 2.0),
        1.0e-6,
    );
    assert!(result.is_err());
}

#[test]
fn exact_hlr_edges_expose_analytic_and_linear_curves_as_exact_bases() {
    let solid = Solid::cylinder(5.0, DVec3::new(0.0, 0.0, 10.0));
    let result = solid.hidden_line_removal(
        DVec3::ZERO,
        DVec3::new(0.0, 0.0, 1.0),
        DVec3::new(1.0, 0.0, 0.0),
        1.0e-6,
    ).expect("OCCT exact HLR should succeed for a cylinder");

    let edges = result.visible_edges.iter()
        .chain(result.hidden_edges.iter())
        .chain(result.outline_edges.iter())
        .collect::<Vec<_>>();
    assert!(!edges.is_empty());
    for edge in edges {
        let basis = edge.nurbs_data().expect(
            "linear and conic HLR curves should have an exact B-spline basis",
        );
        assert!(basis.degree > 0);
        assert!(basis.control_points.len() >= 2);
        assert!(basis.first.is_finite() && basis.last.is_finite());
        assert!(basis.first < basis.last);
    }
}
