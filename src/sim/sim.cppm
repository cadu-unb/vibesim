// Simulation: netlist compiler, event-driven engine, background sim thread.
//
// Storage model: every canonical *bit* of every net gets a home (word, bit) in
// a flat array of 64-bit words. A bus that is never split owns a whole word, so
// ports normally read/write with a single shift+mask ("slice"). Splitters and
// subcircuit boundaries just merge bits in a union-find at compile time, so they
// cost nothing at run time.
//
// Evaluation is unit-delay and two-phase:
//   A) evaluate every component queued for this delta; changed outputs mark
//      the words they drive dirty;
//   B) re-resolve dirty words from their drivers (tri-state / pull aware);
//      words that changed queue their fanout for the next delta.
export module vs.sim;
import std;
import vs.model;

export namespace vs {

struct Slice {
    u32 word;
    u8 shift; // first bit within the word
    u8 len;
    u8 dst;   // first bit within the port value
};

struct SimPort {
    Slice s0{};        // first slice inlined: most ports have exactly one
    u32 slice_begin = 0;
    u16 nslices = 0;
    u8 width = 0;
    u8 is_out = 0;
    u32 out_slot = ~0u; // unconnected ports (nslices == 0) read as all-Z
};

// A net word's value: both planes side by side so a read costs one cache line.
struct WordVal {
    u64 v = 0, x = 0;
};

struct Driver {
    u32 out_slot;
    Slice s;
};

// Hot per-component data touched on every evaluation (20 bytes).
struct SimComp {
    CompType type;
    u8 w = 1, w2 = 1, sel = 1, mode = 0, n = 0;
    u32 negate = 0;
    u32 port_begin = 0;
    u32 state = 0; // offset into state arena
};

// Cold per-component data (memories, constants, clocks).
struct SimCompExt {
    u64 mem = 0;   // offset into memory arena
    u64 param = 0; // constant value / counter max
    u32 hi = 1, lo = 1;
    u64 key = 0;   // stable identity (instance path + uid) for state preservation
};

struct CompileError {
    int circuit;
    Vec2i pos;
    std::string msg;
};

// Per circuit-instance view data (top level is instance 0).
struct Instance {
    int circuit = 0;
    int parent = -1;
    u32 parent_comp = 0;       // component index within parent circuit
    u64 key = 0;
    std::vector<u32> comp_port;  // per component: first SimPort index (ports in layout order)
    std::vector<i32> comp_sim;   // per component: engine comp index or -1
    std::vector<i32> comp_child; // per component: child instance or -1
    std::vector<u32> group_port; // per connection group: a SimPort covering the group's bits
};

// Per circuit connectivity shared by all of its instances.
struct CircuitView {
    bool valid = false;
    std::vector<u8> group_bad;   // per group: width conflict
    std::vector<u32> wire_group; // per wire index -> group
    std::unordered_map<Vec2i, u32, Vec2iHash> point_group; // grid point -> group
};

struct Netlist {
    u32 nwords = 0;
    std::vector<u8> word_width;
    std::vector<u64> pull_up, pull_down, pull_err;
    std::vector<u32> drv_begin; // CSR, size nwords+1
    std::vector<Driver> drv;
    std::vector<u32> fan_begin; // CSR, size nwords+1
    std::vector<u32> fan;
    std::vector<SimPort> ports;
    std::vector<Slice> slices;
    u32 nout = 0;
    std::vector<SimComp> comps;
    std::vector<SimCompExt> ext;
    std::vector<u32> clocks;
    u32 state_size = 0;
    u64 mem_size = 0;
    std::vector<std::pair<u64, std::vector<u64>>> mem_init; // (offset, contents) copied on engine load
    std::vector<Instance> instances;
    std::vector<CircuitView> views; // indexed by circuit
    std::vector<CompileError> errors;
    u64 generation = 0;
};

std::shared_ptr<Netlist> compile(const Project& proj, u64 generation);

// Read a port value from word arrays.
inline Value read_port(const Slice* slices, const SimPort& p, const WordVal* wd) {
    if (p.nslices == 1) [[likely]] {
        const Slice& s = p.s0;
        const u64 m = width_mask(s.len);
        const WordVal& w = wd[s.word];
        return {((w.v >> s.shift) & m) << s.dst, ((w.x >> s.shift) & m) << s.dst, p.width};
    }
    if (p.nslices == 0) return Value::floating(p.width);
    u64 v = 0, x = 0;
    const Slice* s = slices + p.slice_begin;
    for (u32 i = 0; i < p.nslices; ++i) {
        u64 m = width_mask(s[i].len);
        v |= ((wd[s[i].word].v >> s[i].shift) & m) << s[i].dst;
        x |= ((wd[s[i].word].x >> s[i].shift) & m) << s[i].dst;
    }
    return {v, x, p.width};
}
inline Value read_port(const Netlist& nl, const SimPort& p, const WordVal* wd) {
    return read_port(nl.slices.data(), p, wd);
}

struct SettleResult {
    u64 deltas = 0;
    bool oscillating = false;
};

class Engine {
public:
    void load(std::shared_ptr<const Netlist> nl, const Engine* prev = nullptr);
    const Netlist* netlist() const { return nl_.get(); }
    const std::shared_ptr<const Netlist>& netlist_shared() const { return nl_; }

    void poke(u32 comp, Value v);
    void set_button(u32 comp, bool down);
    void tick();             // advance every clock by one tick
    void reset();            // clear sequential state, restart clocks
    bool step_delta();       // one unit-delay step; false when settled
    SettleResult settle(u64 max_deltas = 100000);
    void mem_write(u32 comp, u64 addr, u64 val);

    inline Value port_value(u32 port) const { return read_port(slices_, ports_[port], words_.data()); }

    std::vector<WordVal> words_; // net word values
    std::vector<u64> state_;     // per-component state arena
    std::vector<u64> mem_;       // RAM/ROM arena
    u64 ticks = 0;
    u64 evals = 0;
    bool pending() const { return !cur_.empty(); }

private:
    // Note: in-class definitions are *not* implicitly inline inside a module, so hot helpers say so.
    inline void queue(u32 c) { if (!queued_[c]) { queued_[c] = 1; cur_.push_back(c); } }
    void eval(u32 c);
    Value in(const SimComp& c, int i) const;
    void out(const SimComp& c, int i, u64 v, u64 x);
    inline void out(const SimComp& c, int i, Value val) { out(c, i, val.v, val.x); }
    void resolve(u32 w);
    void init_outputs();

    std::shared_ptr<const Netlist> nl_;
    // raw views into *nl_ for the hot loop
    const SimPort* ports_ = nullptr;
    const Slice* slices_ = nullptr;
    const SimComp* comps_ = nullptr;
    const SimCompExt* ext_ = nullptr;
    std::vector<WordVal> outs_;  // output slot values
    std::vector<u8> queued_, word_dirty_;
    std::vector<u32> cur_, next_, dirty_words_;
};

// ---------------------------------------------------------------------------
// Background simulation thread

struct Snapshot {
    u64 generation = 0;
    std::shared_ptr<const Netlist> nl;
    std::vector<WordVal> words;
    std::vector<u64> state;
    u64 ticks = 0;
    u64 evals = 0;
    bool oscillating = false;
    bool running = false;
    double tick_rate = 0; // measured ticks/s
    u32 mem_comp = ~0u;   // memory view (for hex editor)
    u64 mem_offset = 0;
    std::vector<u64> mem;
    // waveform trace: samples x ports, oldest first
    u64 trace_id = 0;
    u32 trace_nports = 0;
    std::vector<u64> trace_ticks;
    std::vector<WordVal> trace_vals;
};

struct SimCommand {
    enum Kind { Load, Poke, Button, Run, Freq, Tick, Step, Reset, MemWrite, MemView, Settle, Trace } kind;
    std::shared_ptr<const Netlist> nl;
    u32 comp = 0;
    Value val;
    u64 a = 0, b = 0;
    double f = 0;
    std::vector<u32> ports; // Trace: port indices to record
};

class SimThread {
public:
    SimThread();
    ~SimThread();
    void send(SimCommand c);
    // Returns the newest snapshot (call once per frame on the UI thread).
    const Snapshot& snapshot() { snap_.update(); return snap_.read(); }
    // Blocks until the thread has processed every command sent so far and published.
    void sync();

private:
    void run();
    void publish(bool force);
    void record();
    Engine eng_;
    TripleBuffer<Snapshot> snap_;
    CommandQueue<SimCommand> cmds_;
    std::mutex m_;
    std::condition_variable cv_;
    std::atomic<bool> quit_{false};
    std::atomic<u64> sent_{0}, done_{0};
    std::thread th_;
    // owned by the sim thread
    bool running_ = false, oscillating_ = false;
    double freq_ = 1.0; // ticks per second; <= 0 means unlimited
    u32 mem_comp_ = ~0u;
    u64 mem_offset_ = 0, mem_count_ = 0;
    std::chrono::steady_clock::time_point last_pub_{}, next_tick_{};
    double rate_ = 0;
    u64 rate_ticks_ = 0;
    std::chrono::steady_clock::time_point rate_t0_{};
    static constexpr std::size_t kTraceCap = 4096;
    std::vector<u32> trace_ports_;
    std::deque<u64> trace_ticks_;
    std::deque<std::vector<WordVal>> trace_vals_;
    u64 trace_id_ = 0;
};

} // namespace vs
