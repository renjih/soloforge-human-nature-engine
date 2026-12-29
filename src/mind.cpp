#include "hne/engine.hpp"
#include <algorithm>
#include <set>
#include <stdexcept>

namespace hne {
std::optional<Evidence> Mind::record(Key k) const {
    auto it = visible_.find(k);
    if (it == visible_.end()) return std::nullopt;
    return it->second;
}
std::optional<bool> Mind::knows(Key k) const {
    if (auto e = record(k)) return e->yes;
    return std::nullopt;
}
int Mind::attribution(Id episode, Id subject) const {
    if (self_ == subject || knows({episode, subject, Topic::free_choice}) != true) return 0;
    auto kept = knows({episode, subject, Topic::kept});
    if (!kept) return 0;
    if (*kept) return 4;
    return knows({episode, subject, Topic::timely_notice}) == true ? -4 : 0;
}
void Mind::update(const Evidence& e, bool expiry) {
    auto k = e.key;
    auto& latest = watermark_[k];
    if (expiry ? e.revision != latest : e.revision <= latest) return;
    auto old = attribution(k.episode, k.subject);
    if (expiry) visible_.erase(k);
    else {
        visible_[k] = e;
        latest = e.revision;
    }
    auto delta = attribution(k.episode, k.subject) - old;
    if (delta) trust_[k.subject] += delta;
}
Score Mind::trust(Id subject) const {
    auto it = trust_.find(subject);
    return it == trust_.end() ? 0 : it->second;
}
History Mind::history(Id judge) const {
    auto it = history_.find(judge);
    return it == history_.end() ? History{} : it->second;
}
std::optional<bool> Mind::receipt(Id ticket) const {
    auto it = receipts_.find(ticket);
    if (it == receipts_.end()) return std::nullopt;
    return it->second;
}

Decision Mind::choose(Situation s, std::span<const Option> options) const {
    if (!s.episode || s.energy < 0 || s.pressure < 0) throw std::invalid_argument("situation");
    const auto& p = profile_;
    const bool absent = knows({s.episode,s.other,Topic::present}) == false;
    const bool watched = knows({s.episode,self_,Topic::observed}) == true;
    const bool rewarded = knows({s.episode,self_,Topic::reward}) == true;
    const bool free = knows({s.episode,self_,Topic::free_choice}) == true;
    Decision out;
    std::set<Id> seen;
    Score best = 0;
    out.reasons.reserve(options.size());
    for (auto a : options) {
        if (!a.id || !seen.insert(a.id).second || a.effort < 0 || a.risk < 0 ||
            (a.needs_presence && !s.other)) throw std::invalid_argument("option");
        Reason r{a.id};
        if (a.effort > s.energy) r.block = Block::exhausted;
        else if (a.risk > p.danger_limit) r.block = Block::danger;
        else if (a.needs_presence && absent) r.block = Block::absent;
        else if (a.needs_refusal_right && !free) r.block = Block::no_right;
        else {
            r.immediate = Score(a.gain) - a.effort;
            r.safety = -Score(p.caution) * a.risk;
            if (a.honors) {
                if (s.committed) r.obligation = p.duty;
                r.immediate -= s.pressure;
                r.relation = std::clamp<Score>(trust(s.other), -8, 8) * p.affinity;
                if (watched && rewarded) r.prospect = p.ambition;
            }
            if (!out.choice || r.total() > best || (r.total() == best && a.id < out.choice)) {
                best = r.total();
                out.choice = a.id;
            }
        }
        out.reasons.push_back(r);
    }
    return out;
}
} // namespace hne
