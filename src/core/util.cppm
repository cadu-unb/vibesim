// Small shared utilities: grid points, union-find, thread hand-off primitives.
export module vs.util;
import std;
import vs.value;

export namespace vs {

struct Vec2i {
    i32 x = 0, y = 0;
    constexpr Vec2i operator+(Vec2i o) const { return {x + o.x, y + o.y}; }
    constexpr Vec2i operator-(Vec2i o) const { return {x - o.x, y - o.y}; }
    constexpr bool operator==(const Vec2i&) const = default;
    constexpr auto operator<=>(const Vec2i&) const = default;
};

struct Vec2iHash {
    std::size_t operator()(Vec2i p) const noexcept {
        u64 k = (u64(u32(p.x)) << 32) | u32(p.y);
        k ^= k >> 33; k *= 0xff51afd7ed558ccdull; k ^= k >> 33;
        return std::size_t(k);
    }
};

struct Rect {
    Vec2i min, max; // inclusive bounds in grid units
    constexpr bool contains(Vec2i p) const { return p.x >= min.x && p.x <= max.x && p.y >= min.y && p.y <= max.y; }
    constexpr bool overlaps(const Rect& o) const {
        return min.x <= o.max.x && max.x >= o.min.x && min.y <= o.max.y && max.y >= o.min.y;
    }
};

// Facing: 0 = east (default), 1 = south, 2 = west, 3 = north. Screen y grows down.
constexpr Vec2i rotate(Vec2i p, int facing) {
    switch (facing & 3) {
    case 1: return {-p.y, p.x};
    case 2: return {-p.x, -p.y};
    case 3: return {p.y, -p.x};
    default: return p;
    }
}

class UnionFind {
public:
    UnionFind() = default;
    explicit UnionFind(std::size_t n) { reset(n); }
    void reset(std::size_t n) { parent_.resize(n); std::iota(parent_.begin(), parent_.end(), u32(0)); }
    u32 add() { parent_.push_back(u32(parent_.size())); return parent_.back(); }
    u32 add_n(u32 n) {
        u32 base = u32(parent_.size());
        for (u32 i = 0; i < n; ++i) parent_.push_back(base + i);
        return base;
    }
    u32 find(u32 a) {
        while (parent_[a] != a) { parent_[a] = parent_[parent_[a]]; a = parent_[a]; }
        return a;
    }
    void unite(u32 a, u32 b) {
        a = find(a); b = find(b);
        if (a != b) parent_[std::max(a, b)] = std::min(a, b); // keep lowest id as root (stable)
    }
    std::size_t size() const { return parent_.size(); }
private:
    std::vector<u32> parent_;
};

// Mutex-guarded queue for UI -> sim thread commands (low volume, simplicity wins).
template <class T>
class CommandQueue {
public:
    void push(T t) { std::lock_guard l(m_); q_.push_back(std::move(t)); }
    bool pop(T& out) {
        std::lock_guard l(m_);
        if (q_.empty()) return false;
        out = std::move(q_.front()); q_.pop_front();
        return true;
    }
    bool empty() { std::lock_guard l(m_); return q_.empty(); }
private:
    std::mutex m_;
    std::deque<T> q_;
};

// Lock-free triple buffer: one writer publishes, one reader always sees the newest complete value.
template <class T>
class TripleBuffer {
public:
    T& write_slot() { return buf_[back_]; }
    void publish() {
        int prev = shared_.exchange(back_ | kDirty, std::memory_order_acq_rel);
        back_ = prev & kIdx;
    }
    // Returns true if a new value was swapped in.
    bool update() {
        if (!(shared_.load(std::memory_order_relaxed) & kDirty)) return false;
        int prev = shared_.exchange(front_, std::memory_order_acq_rel);
        front_ = prev & kIdx;
        return true;
    }
    const T& read() const { return buf_[front_]; }
private:
    static constexpr int kDirty = 4, kIdx = 3;
    T buf_[3]{};
    int back_ = 0, front_ = 1;
    std::atomic<int> shared_{2};
};

} // namespace vs
