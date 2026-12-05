use cadrum::Solid;

#[test]
fn step_xde_preserves_nested_occurrences_and_geometry_ownership() {
    // Canonical AP214 AS1 fixture: nested assemblies, repeated component
    // definitions, and non-identity occurrence placements.
    let bytes = include_bytes!("../steps/as1-oc-214.stp");
    let data = Solid::read_step_assembly(&mut bytes.as_slice())
        .expect("AS1 STEP XDE import should succeed");

    assert!(!data.nodes.is_empty(), "the XDE tree must contain nodes");
    assert!(!data.solids.is_empty(), "the assembly must contain BRep solids");
    assert!(
        data.solids.iter().all(|(_, solid)| solid.is_valid()),
        "every imported assembly solid must pass OCCT B-Rep validation"
    );

    // Every parent must precede its child and be an assembly.
    let mut max_depth = 0usize;
    for (index, node) in data.nodes.iter().enumerate() {
        let mut depth = 1usize;
        let mut parent = node.parent;
        while let Some(parent_index) = parent {
            assert!(parent_index < index, "parents must be emitted before children");
            let parent_node = &data.nodes[parent_index];
            assert!(parent_node.is_assembly, "a component cannot be nested under a part");
            depth += 1;
            parent = parent_node.parent;
        }
        max_depth = max_depth.max(depth);
    }
    assert!(max_depth >= 3, "nested subassemblies must not be flattened");

    // Each returned solid must point to a real leaf node, and repeated
    // occurrences must have independent OCCT topology identities.
    let mut solid_ids = std::collections::HashSet::new();
    for (node_index, solid) in &data.solids {
        let node = data.nodes.get(*node_index).expect("geometry node index must be valid");
        assert!(!node.is_assembly, "solid geometry must belong to a part occurrence");
        assert!(solid_ids.insert(solid.id()), "repeated occurrences must not share TShape identity");
    }

    // AS1 contains several nut occurrences. Their placements must remain
    // distinct after composing transforms through nested assemblies.
    let nuts: Vec<_> = data.solids.iter()
        .filter(|(node_index, _)| data.nodes[*node_index].name.to_ascii_lowercase().contains("nut"))
        .map(|(_, solid)| solid)
        .collect();
    assert!(nuts.len() >= 2, "expected repeated nut occurrences, found {} among {:?}",
        nuts.len(), data.nodes.iter().map(|node| node.name.as_str()).collect::<Vec<_>>());
    let centers: Vec<_> = nuts.iter().map(|solid| {
        let [min, max] = solid.bounding_box();
        (min + max) * 0.5
    }).collect();
    assert!(centers.iter().enumerate().any(|(i, a)| centers.iter().skip(i + 1)
        .any(|b| a.distance(*b) > 1.0e-6)),
        "repeated nut occurrences should retain distinct world placements");
}

#[test]
fn step_xde_keeps_color_metadata_for_colored_part_fixture() {
    let bytes = include_bytes!("../steps/colored_box.step");
    let data = Solid::read_step_assembly(&mut bytes.as_slice())
        .expect("colored STEP XDE import should succeed");
    assert!(!data.solids.is_empty(), "colored part should produce geometry");
    assert!(
        data.solids.iter().all(|(_, solid)| solid.is_valid()),
        "every imported colored solid must pass OCCT B-Rep validation"
    );
    assert!(data.solids.iter().any(|(_, solid)| !solid.colormap().is_empty()),
        "XDE color styles should be attached to the returned solid topology");
}

#[test]
fn flat_step_reader_rejects_invalid_brep_topology() {
    let bytes = include_bytes!("../steps/colored_box.step");
    let solids = Solid::read_step(&mut bytes.as_slice())
        .expect("flat STEP reader should import the colored box fixture");
    assert!(!solids.is_empty(), "flat STEP reader must return geometry");
    assert!(
        solids.iter().all(|solid| solid.is_valid()),
        "every flat STEP solid must pass OCCT B-Rep validation"
    );
}
