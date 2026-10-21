// Document model: re-exports the type and registry modules plus placement helpers.
export module vs.model;
import std;
export import vs.value;
export import vs.util;
export import vs.types;
export import vs.registry;

export namespace vs {

Vec2i to_world(const Component& c, Vec2i local) { return c.pos + rotate(local, c.facing); }

Rect world_rect(const Component& c, const Rect& local) {
    Vec2i a = to_world(c, local.min), b = to_world(c, local.max);
    return {{std::min(a.x, b.x), std::min(a.y, b.y)}, {std::max(a.x, b.x), std::max(a.y, b.y)}};
}

} // namespace vs
