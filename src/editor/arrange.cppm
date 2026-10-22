// Layered (Sugiyama-style) graph layout used to auto-arrange components.
//
//   1. break cycles (DFS back edges are ignored for layering)
//   2. longest-path layering; nodes may be pinned to the first/last layer, and
//      unpinned sources are pulled right next to their first consumer
//   3. barycenter sweeps to reduce crossings
//   4. coordinates: columns sized by their widest node plus a routing channel
//      that grows with the number of edges crossing it; within a column each
//      node is placed at the average height of its predecessors, then pushed
//      down to keep a gap
export module vs.arrange;
import std;
import vs.model;

export namespace vs {

struct LNode {
    i32 w = 1, h = 1;      // size in grid units
    int pin = 0;           // 0 = free, 1 = first layer, 2 = last layer
    float hint = 0;        // initial ordering key (e.g. current y)
};

struct LEdge {
    u32 from, to;
};

struct LayoutOptions {
    int min_hgap = 5;  // columns: minimum routing channel
    int vgap = 3;      // rows: gap between stacked nodes
};

// Returns the top-left corner of every node (layout origin at 0,0).
std::vector<Vec2i> layered_layout(const std::vector<LNode>& nodes, const std::vector<LEdge>& edges_in, LayoutOptions opt = {}) {
    const std::size_t n = nodes.size();
    std::vector<Vec2i> out(n);
    if (n == 0) return out;

    std::vector<std::vector<u32>> succ(n), pred(n);
    for (auto& e : edges_in)
        if (e.from != e.to && e.from < n && e.to < n) succ[e.from].push_back(e.to);
    for (auto& s : succ) { std::ranges::sort(s); s.erase(std::unique(s.begin(), s.end()), s.end()); }

    // 1. cycle breaking: iterative DFS, sources first (pinned-first, then no in-edges, then by hint)
    std::vector<u32> indeg(n, 0);
    for (u32 v = 0; v < n; ++v) for (u32 w : succ[v]) ++indeg[w];
    std::vector<u32> roots(n);
    std::iota(roots.begin(), roots.end(), 0u);
    std::ranges::stable_sort(roots, [&](u32 a, u32 b) {
        auto key = [&](u32 v) { return std::tuple(nodes[v].pin == 1 ? 0 : indeg[v] == 0 ? 1 : 2, nodes[v].hint); };
        return key(a) < key(b);
    });
    std::vector<u8> state(n, 0); // 0 new, 1 on stack, 2 done
    std::vector<std::vector<u32>> fwd(n);
    for (u32 r : roots) {
        if (state[r]) continue;
        std::vector<std::pair<u32, std::size_t>> stack{{r, 0}};
        state[r] = 1;
        while (!stack.empty()) {
            auto& [v, i] = stack.back();
            if (i < succ[v].size()) {
                u32 w = succ[v][i++];
                if (nodes[w].pin == 1 || nodes[v].pin == 2) continue; // never flow into inputs / out of outputs
                if (state[w] == 1) continue;                          // back edge: ignore
                fwd[v].push_back(w);
                if (state[w] == 0) { state[w] = 1; stack.push_back({w, 0}); }
            } else {
                state[v] = 2;
                stack.pop_back();
            }
        }
    }
    for (u32 v = 0; v < n; ++v) for (u32 w : fwd[v]) pred[w].push_back(v);

    // 2. longest-path layering on the DAG (Kahn order)
    std::vector<int> layer(n, 0);
    std::vector<u32> deg(n, 0), order;
    for (u32 v = 0; v < n; ++v) deg[v] = u32(pred[v].size());
    for (u32 v = 0; v < n; ++v) if (!deg[v]) order.push_back(v);
    for (std::size_t i = 0; i < order.size(); ++i)
        for (u32 w : fwd[order[i]]) {
            layer[w] = std::max(layer[w], layer[order[i]] + 1);
            if (--deg[w] == 0) order.push_back(w);
        }
    // pull free sources next to their earliest consumer (constants, ground...)
    for (auto it = order.rbegin(); it != order.rend(); ++it) {
        u32 v = *it;
        if (nodes[v].pin || !pred[v].empty() || fwd[v].empty()) continue;
        int m = std::numeric_limits<int>::max();
        for (u32 w : fwd[v]) m = std::min(m, layer[w]);
        layer[v] = std::max(0, m - 1);
    }
    int maxl = 0;
    for (u32 v = 0; v < n; ++v) if (nodes[v].pin != 2) maxl = std::max(maxl, layer[v]);
    bool any_last = false;
    for (u32 v = 0; v < n; ++v) {
        if (nodes[v].pin == 1) layer[v] = 0;
        if (nodes[v].pin == 2) { layer[v] = maxl + 1; any_last = true; }
    }
    // shift so that layer 0 is used, and keep pinned-first nodes alone in front when needed
    const int nlayers = maxl + (any_last ? 2 : 1);
    std::vector<std::vector<u32>> L(nlayers);
    for (u32 v = 0; v < n; ++v) L[layer[v]].push_back(v);
    for (auto& l : L) std::ranges::stable_sort(l, [&](u32 a, u32 b) { return nodes[a].hint < nodes[b].hint; });

    // 3. barycenter ordering (neighbours in any other layer, normalised position)
    std::vector<float> pos(n, 0);
    auto renumber = [&] {
        for (auto& l : L)
            for (std::size_t i = 0; i < l.size(); ++i) pos[l[i]] = l.size() > 1 ? float(i) / float(l.size() - 1) : 0.5f;
    };
    renumber();
    for (int iter = 0; iter < 8; ++iter) {
        const bool down = iter % 2 == 0;
        for (int li = down ? 1 : nlayers - 2; down ? li < nlayers : li >= 0; li += down ? 1 : -1) {
            auto& l = L[li];
            std::vector<std::pair<float, u32>> key;
            for (std::size_t i = 0; i < l.size(); ++i) {
                u32 v = l[i];
                const auto& nb = down ? pred[v] : fwd[v];
                float b = pos[v];
                if (!nb.empty()) { b = 0; for (u32 w : nb) b += pos[w]; b /= float(nb.size()); }
                key.push_back({b, v});
            }
            std::ranges::stable_sort(key, {}, &std::pair<float, u32>::first);
            for (std::size_t i = 0; i < l.size(); ++i) l[i] = key[i].second;
            for (std::size_t i = 0; i < l.size(); ++i) pos[l[i]] = l.size() > 1 ? float(i) / float(l.size() - 1) : 0.5f;
        }
    }

    // 4. coordinates
    std::vector<int> cross(nlayers, 0); // edges passing through the channel right of layer l
    for (u32 v = 0; v < n; ++v)
        for (u32 w : fwd[v])
            for (int l = layer[v]; l < layer[w]; ++l) ++cross[l];
    std::vector<i32> colx(nlayers, 0);
    i32 x = 0;
    for (int l = 0; l < nlayers; ++l) {
        colx[l] = x;
        i32 wmax = 0;
        for (u32 v : L[l]) wmax = std::max(wmax, nodes[v].w);
        x += wmax + opt.min_hgap + std::min(cross[l], 20);
    }
    std::vector<float> cy(n, 0);
    for (int l = 0; l < nlayers; ++l) {
        i32 bottom = std::numeric_limits<i32>::min() / 2;
        for (u32 v : L[l]) {
            float want = 0;
            int cnt = 0;
            for (u32 w : pred[v]) if (layer[w] < l) { want += cy[w]; ++cnt; }
            i32 top = cnt ? i32(std::lround(want / float(cnt) - float(nodes[v].h) / 2)) : bottom + opt.vgap;
            if (bottom > std::numeric_limits<i32>::min() / 2) top = std::max(top, bottom + opt.vgap);
            else if (!cnt) top = 0;
            out[v] = {colx[l], top};
            cy[v] = float(top) + float(nodes[v].h) / 2;
            bottom = top + nodes[v].h;
        }
    }
    // normalise so the layout starts at y = 0
    i32 miny = std::numeric_limits<i32>::max();
    for (auto& p : out) miny = std::min(miny, p.y);
    for (auto& p : out) p.y -= miny;
    return out;
}

} // namespace vs
