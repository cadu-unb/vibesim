// Event-driven, unit-delay evaluator.
module vs.sim;
import std;
import vs.model;

namespace vs {
namespace {

using u128 = unsigned __int128;

u32 state_len(const Netlist& nl, u32 i) {
    return (i + 1 < nl.comps.size() ? nl.comps[i + 1].state : nl.state_size) - nl.comps[i].state;
}

constexpr bool is_one(const Value& v) { return v.bit(0) == 1; }
constexpr bool is_zero(const Value& v) { return v.bit(0) == 0; }

// Random Generator: the 48-bit linear congruential generator also used by java.util.Random.
constexpr u64 kRngMul = 0x5DEECE66Dull, kRngAdd = 0xB, kRngMask = (1ull << 48) - 1;

// Return the generator state a simulation starts from. Seed 0 asks for a different sequence
// on every (re)start, so it is replaced by the system clock mixed with `key`, which keeps two
// generators loaded in the same instant apart.
u64 rng_initial(u64 seed, u64 key) {
    if (seed == 0) seed = u64(std::chrono::system_clock::now().time_since_epoch().count()) ^ (key * 0x9E3779B97F4A7C15ull);
    return (seed ^ kRngMul) & kRngMask;
}

// Advance a generator state by one step.
constexpr u64 rng_next(u64 s) { return (s * kRngMul + kRngAdd) & kRngMask; }

} // namespace

void Engine::load(std::shared_ptr<const Netlist> nl, const Engine* prev) {
    std::shared_ptr<const Netlist> old_nl;
    std::vector<u64> old_state, old_mem;
    if (prev && prev->nl_) {
        old_nl = prev->nl_;
        old_state = prev->state_;
        old_mem = prev->mem_;
        ticks = prev->ticks;
    } else {
        ticks = 0;
    }
    nl_ = std::move(nl);
    const Netlist& N = *nl_;
    ports_ = N.ports.data();
    slices_ = N.slices.data();
    comps_ = N.comps.data();
    ext_ = N.ext.data();

    words_.resize(N.nwords);
    for (u32 w = 0; w < N.nwords; ++w) words_[w] = {0, width_mask(N.word_width[w])};
    outs_.assign(N.nout, {0, ~0ull}); // outputs start floating
    state_.assign(N.state_size, 0);
    mem_.assign(N.mem_size, 0);
    for (auto& [off, data] : N.mem_init) std::ranges::copy(data, mem_.begin() + i64(off));
    queued_.assign(N.comps.size(), 0);
    word_dirty_.assign(N.nwords, 0);
    cur_.clear(); next_.clear(); dirty_words_.clear();

    for (u32 i = 0; i < N.comps.size(); ++i) {
        const SimComp& c = N.comps[i];
        u64* st = state_.data() + c.state;
        switch (c.type) {
        case CompType::PinIn: st[0] = ext_[i].param & width_mask(c.w); break;
        case CompType::DFF: case CompType::TFF: case CompType::JKFF: case CompType::SRFF:
        case CompType::Register: case CompType::Counter: case CompType::RAM: st[1] = 2; break;
        case CompType::ShiftRegister: st[0] = 2; break;
        case CompType::RandomGenerator: st[0] = st[2] = rng_initial(ext_[i].param, ext_[i].key); st[1] = 2; break;
        default: break;
        }
    }

    if (old_nl) {
        std::unordered_map<u64, u32> old_index;
        old_index.reserve(old_nl->comps.size());
        for (u32 i = 0; i < old_nl->comps.size(); ++i) old_index.emplace(old_nl->ext[i].key, i);
        for (u32 i = 0; i < N.comps.size(); ++i) {
            const SimComp& c = N.comps[i];
            auto it = old_index.find(N.ext[i].key);
            if (it == old_index.end()) continue;
            const SimComp& o = old_nl->comps[it->second];
            if (o.type != c.type) continue;
            u32 len = state_len(N, i);
            if (len == state_len(*old_nl, it->second))
                std::copy_n(old_state.begin() + o.state, len, state_.begin() + c.state);
            if (c.type == CompType::PinIn) state_[c.state] &= width_mask(c.w);
            if (c.type == CompType::RAM && o.sel == c.sel)
                std::copy_n(old_mem.begin() + i64(old_nl->ext[it->second].mem), 1ull << c.sel, mem_.begin() + i64(ext_[i].mem));
        }
    }

    for (u32 w = 0; w < N.nwords; ++w) resolve(w);
    for (u32 i = 0; i < N.comps.size(); ++i) queue(i);
}

void Engine::reset() {
    const Netlist& N = *nl_;
    ticks = 0;
    std::vector<u64> pins;
    for (auto& c : N.comps) if (c.type == CompType::PinIn) { pins.push_back(state_[c.state]); pins.push_back(state_[c.state + 1]); }
    auto keep = nl_;
    load(keep, nullptr);
    std::size_t k = 0;
    for (auto& c : N.comps) if (c.type == CompType::PinIn) { state_[c.state] = pins[k++]; state_[c.state + 1] = pins[k++]; }
}

void Engine::poke(u32 ci, Value v) {
    if (!nl_ || ci >= nl_->comps.size()) return;
    const SimComp& c = nl_->comps[ci];
    if (c.type != CompType::PinIn) return;
    state_[c.state] = v.v & width_mask(c.w);
    state_[c.state + 1] = v.x & width_mask(c.w);
    queue(ci);
}

void Engine::set_button(u32 ci, bool down) {
    if (!nl_ || ci >= nl_->comps.size() || nl_->comps[ci].type != CompType::Button) return;
    state_[nl_->comps[ci].state] = down;
    queue(ci);
}

void Engine::mem_write(u32 ci, u64 addr, u64 val) {
    if (!nl_ || ci >= nl_->comps.size()) return;
    const SimComp& c = nl_->comps[ci];
    if (c.type != CompType::RAM && c.type != CompType::ROM) return;
    if (addr >= (1ull << c.sel)) return;
    mem_[ext_[ci].mem + addr] = val & width_mask(c.w);
    queue(ci);
}

void Engine::tick() {
    ++ticks;
    for (u32 ci : nl_->clocks) {
        const SimComp& c = nl_->comps[ci];
        u64 phase = ticks % (ext_[ci].hi + ext_[ci].lo);
        u64 val = phase >= ext_[ci].lo ? 1 : 0;
        if (state_[c.state] != val) { state_[c.state] = val; queue(ci); }
    }
}

bool Engine::step_delta() {
    if (cur_.empty()) return false;
    // Phase A: evaluate; outputs land in outs_ and mark driven words dirty.
    next_.swap(cur_);
    for (u32 c : next_) { queued_[c] = 0; eval(c); }
    next_.clear();
    // Phase B: resolve dirty words; changes queue fanout for the next delta.
    for (u32 w : dirty_words_) { word_dirty_[w] = 0; resolve(w); }
    dirty_words_.clear();
    return !cur_.empty();
}

SettleResult Engine::settle(u64 max_deltas) {
    SettleResult r;
    while (!cur_.empty()) {
        if (r.deltas >= max_deltas) { r.oscillating = true; break; }
        step_delta();
        ++r.deltas;
    }
    return r;
}

[[gnu::always_inline]] inline void Engine::resolve(u32 w) {
    const Netlist& N = *nl_;
    const u64 m = width_mask(N.word_width[w]);
    u64 v, x;
    const u32 b = N.drv_begin[w], e = N.drv_begin[w + 1];
    const Driver* d = N.drv.data();
    if (e - b == 1 && d[b].s.shift == 0 && d[b].s.dst == 0 && d[b].s.len == N.word_width[w]) {
        // single driver covering the whole word (the common case)
        v = outs_[d[b].out_slot].v & m;
        x = outs_[d[b].out_slot].x & m;
    } else {
        v = 0; x = m; // all Z
        for (u32 i = b; i < e; ++i) {
            const Slice& s = d[i].s;
            const u64 lm = width_mask(s.len);
            const u64 dm = lm << s.shift;
            const u64 dv = ((outs_[d[i].out_slot].v >> s.dst) & lm) << s.shift;
            const u64 dx = ((outs_[d[i].out_slot].x >> s.dst) & lm) << s.shift;
            const u64 dz = (dx & ~dv & dm) | ~dm;
            const u64 az = x & ~v;
            const u64 both = ~az & ~dz;
            const u64 eq = ~((v ^ dv) | (x ^ dx));
            const u64 nv = (az & ~dz & dv) | (dz & v) | (both & (v | ~eq));
            const u64 nx = (az & ~dz & dx) | (dz & x) | (both & (x | ~eq));
            v = nv; x = nx;
        }
    }
    if (u64 z = x & ~v & m) {
        const u64 pd = z & N.pull_down[w], pu = z & N.pull_up[w], pe = z & N.pull_err[w];
        x &= ~(pd | pu);
        v |= pu | pe;
    }
    v &= m; x &= m;
    WordVal& cur = words_[w];
    if (v == cur.v && x == cur.x) return;
    cur = {v, x};
    for (u32 i = N.fan_begin[w]; i < N.fan_begin[w + 1]; ++i) queue(N.fan[i]);
}

[[gnu::always_inline]] inline Value Engine::in(const SimComp& c, int i) const {
    return read_port(slices_, ports_[c.port_begin + i], words_.data());
}

[[gnu::always_inline]] inline void Engine::out(const SimComp& c, int i, u64 v, u64 x) {
    const SimPort& p = ports_[c.port_begin + i];
    const u64 m = width_mask(p.width);
    v &= m; x &= m;
    WordVal& o = outs_[p.out_slot];
    if (o.v == v && o.x == x) return;
    o = {v, x};
    if (p.nslices == 1) [[likely]] {
        u32 w = p.s0.word;
        if (!word_dirty_[w]) { word_dirty_[w] = 1; dirty_words_.push_back(w); }
        return;
    }
    const Slice* s = slices_ + p.slice_begin;
    for (u32 k = 0; k < p.nslices; ++k) {
        u32 w = s[k].word;
        if (!word_dirty_[w]) { word_dirty_[w] = 1; dirty_words_.push_back(w); }
    }
}

void Engine::eval(u32 ci) {
    ++evals;
    const SimComp& c = comps_[ci];
    u64* st = state_.data() + c.state;
    const u64 m = width_mask(c.w);
    const Value E = Value::error(c.w);

    switch (c.type) {
    case CompType::PinIn: out(c, 0, st[0], st[1]); break;
    case CompType::Constant: out(c, 0, ext_[ci].param, 0); break;
    case CompType::Power: out(c, 0, ~0ull, 0); break;
    case CompType::Ground: out(c, 0, 0, 0); break;
    case CompType::Clock: case CompType::Button: out(c, 0, st[0], 0); break;

    case CompType::And: case CompType::Nand: {
        const int n = std::clamp<int>(c.n, 2, 32);
        u64 z = 0, o = m;
        for (int i = 0; i < n; ++i) {
            Value a = in(c, 1 + i);
            if ((c.negate >> i) & 1) a.v = ~a.v | a.x;
            z |= ~a.x & ~a.v;
            o &= ~a.x & a.v;
        }
        u64 rx = ~z & ~o & m, rv = ~z & m;
        if (c.type == CompType::Nand) rv = ~rv | rx;
        out(c, 0, rv, rx);
        break;
    }
    case CompType::Or: case CompType::Nor: {
        const int n = std::clamp<int>(c.n, 2, 32);
        u64 z = m, o = 0;
        for (int i = 0; i < n; ++i) {
            Value a = in(c, 1 + i);
            if ((c.negate >> i) & 1) a.v = ~a.v | a.x;
            o |= ~a.x & a.v;
            z &= ~a.x & ~a.v;
        }
        u64 rx = ~o & ~z & m, rv = (o | rx) & m;
        if (c.type == CompType::Nor) rv = ~rv | rx;
        out(c, 0, rv, rx);
        break;
    }
    case CompType::Xor: case CompType::Xnor: case CompType::OddParity: case CompType::EvenParity: {
        // The parity gates have no "exactly one" mode: they always count ones, per bit.
        const bool parity = is_parity(c.type);
        const int n = std::clamp<int>(c.n, 2, 32);
        u64 px = 0, pv = 0, one = 0, two = 0;
        for (int i = 0; i < n; ++i) {
            Value a = in(c, 1 + i);
            if ((c.negate >> i) & 1) a.v = ~a.v | a.x;
            px |= a.x;
            pv ^= a.v;
            u64 kv = a.v & ~a.x;
            two |= one & kv;
            one |= kv;
        }
        u64 rv = (c.mode == 1 && !parity ? (one & ~two) : pv) | px;
        if (c.type == CompType::Xnor || c.type == CompType::EvenParity) rv = ~rv | px;
        out(c, 0, rv, px);
        break;
    }
    case CompType::Not: { Value a = in(c, 1); out(c, 0, ~a.v | a.x, a.x); break; }
    case CompType::Buffer: { Value a = in(c, 1); out(c, 0, a.v | a.x, a.x); break; }
    case CompType::CtrlBuffer: case CompType::CtrlInverter: {
        Value a = in(c, 1), ctl = in(c, 2);
        if (is_one(ctl)) {
            if (c.type == CompType::CtrlBuffer) out(c, 0, a.v | a.x, a.x);
            else out(c, 0, ~a.v | a.x, a.x);
        } else if (is_zero(ctl)) out(c, 0, 0, m);
        else out(c, 0, E);
        break;
    }

    case CompType::Mux: {
        Value s = in(c, 1);
        if (s.x) out(c, 0, E);
        else out(c, 0, in(c, 2 + int(s.v)));
        break;
    }
    case CompType::Demux: case CompType::Decoder: {
        const int n = 1 << c.sel;
        const bool dmx = c.type == CompType::Demux;
        Value s = in(c, 0);
        Value a = dmx ? in(c, 1) : Value::known(1, 1);
        const int first = dmx ? 2 : 1;
        for (int i = 0; i < n; ++i) {
            if (s.x) out(c, first + i, ~0ull, ~0ull);
            else if (u64(i) == s.v) out(c, first + i, a);
            else out(c, first + i, 0, 0);
        }
        break;
    }
    case CompType::PriorityEncoder: {
        const int n = 1 << c.sel;
        int best = -1;
        for (int i = n - 1; i >= 0; --i) if (is_one(in(c, 2 + i))) { best = i; break; }
        if (best < 0) { out(c, 0, 0, ~0ull); out(c, 1, 0, 0); }
        else { out(c, 0, u64(best), 0); out(c, 1, 1, 0); }
        break;
    }
    case CompType::BitSelector: {
        Value d = in(c, 1), s = in(c, 2);
        if (s.x) { out(c, 0, ~0ull, ~0ull); break; }
        u64 sh = s.v * c.w2;
        u64 lm = width_mask(c.w2);
        if (sh >= 64) out(c, 0, 0, 0);
        else out(c, 0, (d.v >> sh) & lm, (d.x >> sh) & lm);
        break;
    }

    case CompType::Adder: case CompType::Subtractor: case CompType::Multiplier: case CompType::Divider: {
        Value a = in(c, 1), b = in(c, 2), k = in(c, 3);
        const bool k_float = k.all_floating();
        if (a.x || b.x || (k.x && !k_float)) { out(c, 0, E); out(c, 4, ~0ull, ~0ull); break; }
        const u64 kv = k_float ? 0 : k.v;
        const int w = c.w;
        switch (c.type) {
        case CompType::Adder: {
            u128 s = u128(a.v) + b.v + (kv & 1);
            out(c, 0, u64(s), 0); out(c, 4, u64(s >> w) & 1, 0);
            break;
        }
        case CompType::Subtractor: {
            u128 rhs = u128(b.v) + (kv & 1);
            out(c, 0, u64(u128(a.v) - rhs), 0); out(c, 4, u128(a.v) < rhs, 0);
            break;
        }
        case CompType::Multiplier: {
            u128 p = u128(a.v) * b.v + kv;
            out(c, 0, u64(p), 0); out(c, 4, u64(p >> w), 0);
            break;
        }
        default: {
            if (b.v == 0) { out(c, 0, E); out(c, 4, ~0ull, ~0ull); break; }
            u128 dividend = (w >= 64 ? 0 : (u128(kv) << w)) | a.v;
            out(c, 0, u64(dividend / b.v), 0); out(c, 4, u64(dividend % b.v), 0);
            break;
        }
        }
        break;
    }
    case CompType::Negator: {
        Value a = in(c, 1);
        if (a.x) out(c, 0, E); else out(c, 0, (~a.v + 1) & m, 0);
        break;
    }
    case CompType::Comparator: {
        Value a = in(c, 3), b = in(c, 4);
        if (a.x || b.x) { out(c, 0, 1, 1); out(c, 1, 1, 1); out(c, 2, 1, 1); break; }
        int cmp;
        if (c.mode == 1 && c.w < 64) {
            i64 sa = i64(a.v << (64 - c.w)) >> (64 - c.w), sb = i64(b.v << (64 - c.w)) >> (64 - c.w);
            cmp = (sa > sb) - (sa < sb);
        } else if (c.mode == 1) {
            cmp = (i64(a.v) > i64(b.v)) - (i64(a.v) < i64(b.v));
        } else cmp = (a.v > b.v) - (a.v < b.v);
        out(c, 0, cmp > 0, 0); out(c, 1, cmp == 0, 0); out(c, 2, cmp < 0, 0);
        break;
    }
    case CompType::Shifter: {
        Value d = in(c, 1), s = in(c, 2);
        if (d.x || s.x) { out(c, 0, E); break; }
        const u64 w = c.w, dist = s.v;
        u64 r = 0;
        switch (c.mode) {
        case 0: r = dist >= w ? 0 : d.v << dist; break;
        case 1: r = dist >= w ? 0 : d.v >> dist; break;
        case 2: {
            i64 sv = w < 64 ? i64(d.v << (64 - w)) >> (64 - w) : i64(d.v);
            r = u64(sv >> std::min<u64>(dist, 63));
            break;
        }
        case 3: { u64 k = dist % w; r = k ? (d.v << k) | (d.v >> (w - k)) : d.v; break; }
        default: { u64 k = dist % w; r = k ? (d.v >> k) | (d.v << (w - k)) : d.v; break; }
        }
        out(c, 0, r & m, 0);
        break;
    }
    case CompType::BitCounter: {
        Value a = in(c, 1);
        if (a.x) out(c, 0, ~0ull, ~0ull); else out(c, 0, u64(std::popcount(a.v)), 0);
        break;
    }
    case CompType::BitFinder: { // mode bit 0: highest-order instead of lowest; bit 1: look for a zero
        Value a = in(c, 2);
        if (a.x) { out(c, 0, ~0ull, ~0ull); out(c, 1, ~0ull, ~0ull); break; }
        // Searching for a zero is searching for a one in the complement, within the input width.
        const u64 bits = (c.mode & 2 ? ~a.v : a.v) & width_mask(c.w);
        const u64 index = !bits ? 0 : c.mode & 1 ? u64(std::bit_width(bits) - 1) : u64(std::countr_zero(bits));
        out(c, 0, index, 0);
        out(c, 1, bits != 0, 0);
        break;
    }
    case CompType::BitExtender: {
        Value a = in(c, 0);
        const int wi = std::min<int>(c.w, c.w2);
        const u64 lo = width_mask(wi), hi = width_mask(c.w2) & ~lo;
        u64 v = a.v & lo, x = a.x & lo;
        if (c.mode == 1) v |= hi;
        else if (c.mode == 2 && c.w2 > c.w) {
            int sb = a.bit(c.w - 1);
            if (sb & 1) v |= hi;
            if (sb & 2) x |= hi;
        }
        out(c, 1, v, x);
        break;
    }

    case CompType::DFF: case CompType::TFF: case CompType::JKFF: case CompType::SRFF: {
        const bool two = c.type == CompType::JKFF || c.type == CompType::SRFF;
        const int clkp = two ? 2 : 1;
        const int now = in(c, clkp).bit(0);
        const bool edge = c.mode == 0 ? (st[1] == 0 && now == 1) : (st[1] == 1 && now == 0);
        st[1] = u64(now);
        if (is_one(in(c, clkp + 4))) st[0] = 0;
        else if (is_one(in(c, clkp + 3))) st[0] = 1;
        else if (edge) {
            const bool d1 = is_one(in(c, 0));
            switch (c.type) {
            case CompType::DFF: st[0] = d1; break;
            case CompType::TFF: if (d1) st[0] ^= 1; break;
            case CompType::JKFF: {
                bool k = is_one(in(c, 1));
                if (d1 && k) st[0] ^= 1; else if (d1) st[0] = 1; else if (k) st[0] = 0;
                break;
            }
            default: {
                bool r = is_one(in(c, 1));
                if (d1 && !r) st[0] = 1; else if (r && !d1) st[0] = 0;
                break;
            }
            }
        }
        out(c, clkp + 1, st[0], 0);
        out(c, clkp + 2, st[0] ^ 1, 0);
        break;
    }
    case CompType::Register: {
        const int now = in(c, 2).bit(0);
        const bool edge = c.mode == 0 ? (st[1] == 0 && now == 1) : (st[1] == 1 && now == 0);
        st[1] = u64(now);
        if (is_one(in(c, 4))) st[0] = 0;
        else if (edge && !is_zero(in(c, 1))) { Value d = in(c, 0); st[0] = d.v & ~d.x & m; }
        out(c, 3, st[0], 0);
        break;
    }
    case CompType::Counter: {
        const u64 max = (ext_[ci].param & m) ? (ext_[ci].param & m) : m;
        const int now = in(c, 3).bit(0);
        const bool edge = c.mode == 0 ? (st[1] == 0 && now == 1) : (st[1] == 1 && now == 0);
        st[1] = u64(now);
        const bool en = !is_zero(in(c, 2));
        if (is_one(in(c, 6))) st[0] = 0;
        else if (edge) {
            if (is_one(in(c, 1))) { Value d = in(c, 0); st[0] = d.v & ~d.x & m; }
            else if (en) st[0] = st[0] >= max ? 0 : st[0] + 1;
        }
        out(c, 4, st[0], 0);
        out(c, 5, en && st[0] == max, 0);
        break;
    }
    case CompType::RandomGenerator: { // ports Q, clk, en, rst; st = current state, last clock level, initial state
        const int now = in(c, 1).bit(0);
        const bool edge = c.mode == 0 ? (st[1] == 0 && now == 1) : (st[1] == 1 && now == 0);
        st[1] = u64(now);
        if (is_one(in(c, 3))) st[0] = st[2];
        else if (edge && !is_zero(in(c, 2))) st[0] = rng_next(st[0]);
        out(c, 0, (st[0] >> 12) & m, 0);
        break;
    }
    case CompType::ShiftRegister: {
        const int n = std::max<int>(1, c.n);
        const int now = in(c, 2).bit(0);
        const bool edge = c.mode == 0 ? (st[0] == 0 && now == 1) : (st[0] == 1 && now == 0);
        st[0] = u64(now);
        if (is_one(in(c, 4))) std::fill_n(st + 1, n, 0);
        else if (edge && !is_zero(in(c, 1))) {
            for (int i = n - 1; i > 0; --i) st[1 + i] = st[i];
            Value d = in(c, 0);
            st[1] = d.v & ~d.x & m;
        }
        out(c, 3, st[n], 0);
        break;
    }
    case CompType::RAM: {
        const u64 size = 1ull << c.sel;
        u64* mem = mem_.data() + ext_[ci].mem;
        Value a = in(c, 0);
        const int now = in(c, 4).bit(0);
        const bool edge = c.mode == 0 ? (st[1] == 0 && now == 1) : (st[1] == 1 && now == 0);
        st[1] = u64(now);
        if (is_one(in(c, 6))) std::fill_n(mem, size, 0);
        else if (edge && !a.x && is_one(in(c, 2))) { Value d = in(c, 1); mem[a.v & (size - 1)] = d.v & ~d.x & m; }
        if (is_zero(in(c, 3))) out(c, 5, 0, m);
        else if (a.x) out(c, 5, E);
        else out(c, 5, mem[a.v & (size - 1)], 0);
        break;
    }
    case CompType::ROM: {
        Value a = in(c, 0);
        if (a.x) out(c, 1, E);
        else out(c, 1, mem_[ext_[ci].mem + (a.v & ((1ull << c.sel) - 1))], 0);
        break;
    }
    default: break;
    }
}

} // namespace vs
