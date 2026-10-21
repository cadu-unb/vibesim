// Background simulation thread: owns the Engine, runs the clock, publishes snapshots.
module vs.sim;
import std;
import vs.model;

namespace vs {

using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

SimThread::SimThread() { th_ = std::thread([this] { run(); }); }

SimThread::~SimThread() {
    quit_ = true;
    { std::lock_guard l(m_); }
    cv_.notify_all();
    th_.join();
}

void SimThread::send(SimCommand c) {
    cmds_.push(std::move(c));
    ++sent_;
    { std::lock_guard l(m_); } // pairs with the predicate check in run(): no lost wake-ups
    cv_.notify_all();
}

void SimThread::sync() {
    const u64 target = sent_.load();
    while (done_.load() < target) std::this_thread::sleep_for(50us);
}

void SimThread::publish(bool) {
    Snapshot& s = snap_.write_slot();
    s.nl = eng_.netlist_shared();
    s.generation = eng_.netlist() ? eng_.netlist()->generation : 0;
    s.words = eng_.words_;
    s.state = eng_.state_;
    s.ticks = eng_.ticks;
    s.evals = eng_.evals;
    s.oscillating = oscillating_;
    s.running = running_;
    s.tick_rate = rate_;
    s.mem_comp = mem_comp_;
    s.mem_offset = mem_offset_;
    s.mem.clear();
    if (auto* nl = eng_.netlist(); nl && mem_comp_ < nl->comps.size()) {
        const SimComp& c = nl->comps[mem_comp_];
        if (c.type == CompType::RAM || c.type == CompType::ROM) {
            u64 size = 1ull << c.sel;
            u64 b = std::min(mem_offset_, size), e = std::min(size, b + mem_count_);
            const u64 base = nl->ext[mem_comp_].mem;
            s.mem.assign(eng_.mem_.begin() + i64(base + b), eng_.mem_.begin() + i64(base + e));
        }
    }
    s.trace_id = trace_id_;
    s.trace_nports = u32(trace_ports_.size());
    s.trace_ticks.assign(trace_ticks_.begin(), trace_ticks_.end());
    s.trace_vals.clear();
    s.trace_vals.reserve(trace_vals_.size() * trace_ports_.size());
    for (auto& row : trace_vals_) s.trace_vals.insert(s.trace_vals.end(), row.begin(), row.end());
    snap_.publish();
}

// Appends (or, for the same tick, overwrites) a waveform sample.
void SimThread::record() {
    if (trace_ports_.empty() || !eng_.netlist()) return;
    std::vector<WordVal> row(trace_ports_.size());
    for (std::size_t i = 0; i < row.size(); ++i) {
        Value v = eng_.port_value(trace_ports_[i]);
        row[i] = {v.v, v.x};
    }
    if (!trace_ticks_.empty() && trace_ticks_.back() == eng_.ticks) {
        trace_vals_.back() = std::move(row);
        return;
    }
    trace_ticks_.push_back(eng_.ticks);
    trace_vals_.push_back(std::move(row));
    if (trace_ticks_.size() > kTraceCap) { trace_ticks_.pop_front(); trace_vals_.pop_front(); }
}

void SimThread::run() {
    bool dirty = true, need_settle = false;
    u64 pending_done = 0;
    rate_t0_ = Clock::now();

    auto do_settle = [&] {
        if (!eng_.netlist()) return;
        auto r = eng_.settle();
        if (r.oscillating) { oscillating_ = true; running_ = false; }
        record();
    };

    while (!quit_) {
        SimCommand cmd;
        while (cmds_.pop(cmd)) {
            ++pending_done;
            dirty = true;
            switch (cmd.kind) {
            case SimCommand::Load:
                eng_.load(cmd.nl, eng_.netlist() ? &eng_ : nullptr);
                trace_ports_.clear(); // port indices belong to the old netlist; a Trace command follows
                trace_ticks_.clear(); trace_vals_.clear(); ++trace_id_;
                oscillating_ = false;
                need_settle = true;
                break;
            case SimCommand::Poke: eng_.poke(cmd.comp, cmd.val); need_settle = true; break;
            case SimCommand::Button: eng_.set_button(cmd.comp, cmd.a != 0); need_settle = true; break;
            case SimCommand::Run:
                running_ = cmd.a != 0;
                if (running_) oscillating_ = false;
                next_tick_ = Clock::now();
                break;
            case SimCommand::Freq: freq_ = cmd.f; next_tick_ = Clock::now(); break;
            case SimCommand::Tick:
                if (!eng_.netlist()) break;
                for (u64 i = 0; i < std::max<u64>(1, cmd.a) && !oscillating_; ++i) { eng_.tick(); do_settle(); }
                break;
            case SimCommand::Step: if (eng_.netlist()) eng_.step_delta(); need_settle = false; break;
            case SimCommand::Reset:
                if (eng_.netlist()) { eng_.reset(); oscillating_ = false; need_settle = true; }
                trace_ticks_.clear(); trace_vals_.clear(); ++trace_id_;
                break;
            case SimCommand::MemWrite: eng_.mem_write(cmd.comp, cmd.a, cmd.b); need_settle = true; break;
            case SimCommand::MemView: mem_comp_ = cmd.comp; mem_offset_ = cmd.a; mem_count_ = cmd.b; break;
            case SimCommand::Settle: oscillating_ = false; need_settle = true; break;
            case SimCommand::Trace:
                trace_ports_ = std::move(cmd.ports);
                trace_ticks_.clear();
                trace_vals_.clear();
                ++trace_id_;
                record();
                break;
            }
        }
        if (need_settle) { do_settle(); need_settle = false; dirty = true; }

        auto now = Clock::now();
        if (running_ && !oscillating_ && eng_.netlist()) {
            if (freq_ <= 0) {
                auto end = now + 8ms;
                do {
                    eng_.tick();
                    do_settle();
                    ++rate_ticks_;
                } while (!oscillating_ && Clock::now() < end && cmds_.empty());
                dirty = true;
            } else if (next_tick_ <= now) {
                const auto period = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0 / freq_));
                int n = 0;
                while (next_tick_ <= now && n < 1000000 && !oscillating_) {
                    eng_.tick();
                    do_settle();
                    next_tick_ += period;
                    ++n;
                    ++rate_ticks_;
                    if ((n & 1023) == 0 && Clock::now() - now > 12ms) break;
                }
                if (next_tick_ < now) next_tick_ = now; // fell behind: drop ticks rather than spiral
                dirty = true;
            }
        }

        now = Clock::now();
        if (auto dt = std::chrono::duration<double>(now - rate_t0_).count(); dt > 0.5) {
            rate_ = double(rate_ticks_) / dt;
            rate_ticks_ = 0;
            rate_t0_ = now;
            dirty = true;
        }
        if (dirty && (now - last_pub_ > 4ms || !running_ || pending_done)) {
            publish(false);
            dirty = false;
            last_pub_ = now;
            done_ += pending_done;
            pending_done = 0;
        }

        Clock::time_point deadline;
        if (running_ && !oscillating_ && freq_ <= 0) continue;
        if (running_ && !oscillating_) deadline = std::min(next_tick_, now + 100ms);
        else deadline = now + 100ms;
        if (dirty) deadline = std::min(deadline, last_pub_ + 5ms);
        std::unique_lock l(m_);
        cv_.wait_until(l, deadline, [&] { return quit_.load() || !cmds_.empty(); });
    }
}

} // namespace vs
