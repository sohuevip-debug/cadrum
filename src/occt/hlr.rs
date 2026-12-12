//! Exact orthographic hidden-line results produced by OCCT HLRBRep.
use super::edge::Edge;

/// Exact projected edge sets. These are OCCT TopoDS_Edge curves, not mesh edges.
pub struct HlrResult {
    pub visible_edges: Vec<Edge>,
    pub hidden_edges: Vec<Edge>,
    pub outline_edges: Vec<Edge>,
}
impl std::fmt::Debug for HlrResult {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.debug_struct("HlrResult")
            .field("visible_edges", &self.visible_edges.len())
            .field("hidden_edges", &self.hidden_edges.len())
            .field("outline_edges", &self.outline_edges.len())
            .finish()
    }
}
