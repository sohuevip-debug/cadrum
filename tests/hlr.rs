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
