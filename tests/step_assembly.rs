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
fn step_xde_exposes_shared_local_definitions_and_world_occurrences() {
    let bytes = include_bytes!("../steps/as1-oc-214.stp");
    let data = Solid::read_step_assembly_instances(&mut bytes.as_slice())
        .expect("STEP XDE definition-instance import should succeed");

    assert!(!data.nodes.is_empty(), "the occurrence tree must contain nodes");
    assert!(!data.definitions.is_empty(), "the document must contain part definitions");
    assert!(data.definitions.iter().all(|definition| {
        definition.solids.iter().all(|solid| solid.is_valid())
    }), "all local definition solids must pass B-Rep validation");

    let mut occurrences_by_definition = std::collections::HashMap::<usize, Vec<usize>>::new();
    for (node_index, node) in data.nodes.iter().enumerate() {
        if let Some(definition_id) = node.definition_id {
            assert!(!node.is_assembly);
            assert!(definition_id < data.definitions.len());
            occurrences_by_definition.entry(definition_id).or_default().push(node_index);
        }
        if let Some(parent) = node.parent {
            assert!(parent < node_index, "parents must precede child occurrences");
            assert!(data.nodes[parent].is_assembly);
        }
        assert!(node.transform.is_finite());
    }

    let repeated = occurrences_by_definition.iter()
        .find(|(_, occurrences)| occurrences.len() >= 2)
        .expect("fixture must contain a reused part definition");
    let definition = &data.definitions[*repeated.0];
    assert!(!definition.solids.is_empty(), "reused definition must have local geometry");

    let [local_min, local_max] = definition.solids[0].bounding_box();
    let local_center = (local_min + local_max) * 0.5;
    let world_centers: Vec<_> = repeated.1.iter()
        .map(|&node_index| data.nodes[node_index].transform.transform_point3(local_center))
        .collect();
    assert!(world_centers.iter().enumerate().any(|(index, center)| {
        world_centers.iter().skip(index + 1).any(|other| center.distance(*other) > 1.0e-6)
    }), "reused local geometry must have distinct world placements");

    let first = &data.nodes[repeated.1[0]];
    let second = &data.nodes[repeated.1[1]];
    assert_eq!(first.definition_id, second.definition_id);
    assert_ne!(first.transform, second.transform);

    // The new local-definition API must reproduce the world-space geometry
    // returned by the compatibility reader when its occurrence matrix is applied.
    let legacy = Solid::read_step_assembly(&mut bytes.as_slice())
        .expect("legacy XDE assembly import should still succeed");
    for (node_index, node) in data.nodes.iter().enumerate() {
        let Some(definition_id) = node.definition_id else { continue };
        let local_solids = &data.definitions[definition_id].solids;
        let placed_solids: Vec<_> = legacy.solids.iter()
            .filter(|(owner, _)| *owner == node_index)
            .map(|(_, solid)| solid)
            .collect();
        assert_eq!(local_solids.len(), placed_solids.len(),
            "local definition solid count must match each legacy occurrence");
        for (local, placed) in local_solids.iter().zip(placed_solids) {
            let expected_center = node.transform.transform_point3(local.center());
            assert!(expected_center.distance(placed.center()) < 1.0e-5,
                "definition-local geometry and occurrence transform must reproduce the legacy world placement");
        }
    }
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

    let instances = Solid::read_step_assembly_instances(&mut bytes.as_slice())
        .expect("colored STEP XDE definition-instance import should succeed");
    assert!(instances.definitions.iter().any(|definition| {
        definition.solids.iter().any(|solid| !solid.colormap().is_empty())
    }), "definition-level XDE colors should remain attached to local geometry");

    let colored_occurrence = instances.nodes.iter().position(|node| node.definition_id.is_some()
        && !instances.definitions[node.definition_id.unwrap()].solids.iter()
            .all(|solid| solid.colormap().is_empty()))
        .expect("colored fixture must expose a colored part occurrence");
    assert!(!instances.effective_colormap(colored_occurrence).unwrap().is_empty(),
        "effective occurrence colors must include definition-level styles");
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


#[test]
fn step_xde_meshes_each_unique_definition_in_local_coordinates() {
    let bytes = include_bytes!("../steps/as1-oc-214.stp");
    let data = Solid::read_step_assembly_instance_mesh(
        &mut bytes.as_slice(),
        Default::default(),
    ).expect("STEP XDE local-definition meshing should succeed");

    assert!(!data.definitions.is_empty());
    assert!(!data.nodes.is_empty());
    assert!(data.definitions.iter().all(|definition| {
        definition.mesh.vertices.len() == definition.mesh.normals.len()
            && definition.mesh.indices.len() % 3 == 0
            && definition.mesh.face_ids.len() == definition.mesh.indices.len() / 3
    }), "each definition mesh must preserve vertex, normal, index and face-ID invariants");
    assert!(data.nodes.iter().enumerate().filter(|(_, node)| node.definition_id.is_some())
        .all(|(index, _)| data.effective_colormap(index).is_some()),
        "every part occurrence must resolve an effective definition/instance color map");

    for node in &data.nodes {
        if let Some(definition_id) = node.definition_id {
            assert!(definition_id < data.definitions.len());
            assert!(node.transform.is_finite());
        }
    }
}
