#include "hne/engine.hpp"
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <tuple>

namespace hne {
namespace {
void require(bool ok, const char* what) {
    if (!ok) throw std::invalid_argument(what);
}
}
bool Engine::Event::operator>(const Event& b) const {
    return std::tie(at, kind, serial) > std::tie(b.at, b.kind, b.serial);
}

void Engine::add(Id id, Profile p) {
    require(id && !people_.contains(id), "actor id");
    for (int v : {p.duty,p.caution,p.ambition,p.affinity,p.danger_limit})
        require(v >= 0 && v <= 1000, "profile range");
    auto& person = people_[id];
    person.self_ = id;
    person.profile_ = p;
    journal_.push_back({1,id,p.duty,p.caution,p.ambition,p.affinity,p.danger_limit});
}
const Mind& Engine::mind(Id id) const { return people_.at(id); }
const Award& Engine::award(Id ticket) const { return awards_.at(ticket); }

void Engine::publish(Evidence e) {
    auto k = e.key;
    require(k.episode && people_.contains(k.subject) && k.topic <= Topic::reward_rate, "fact key");
    if (k.topic == Topic::reward_rate) {
        require(e.yes && e.rate.den && e.rate.den<=1000 && e.rate.num<=e.rate.den, "reward rate");
    } else require(e.rate==Rate{}, "unexpected rate");
    require(!e.source || people_.contains(e.source), "source");
    require(!e.until || e.until > now_, "expired fact");
    auto it = ledger_.find(k);
    if (it != ledger_.end() && e == it->second) return;
    require(e.revision && (it == ledger_.end() || e.revision > it->second.revision), "revision");
    ledger_[k] = e;
    if (k.topic==Topic::reward_rate)
        journal_.push_back({7,k.episode,k.subject,e.revision,e.until,e.source,e.rate.num,e.rate.den});
    else journal_.push_back({2,k.episode,k.subject,Score(k.topic),e.yes,e.revision,e.until,e.source});
}
void Engine::schedule(const Evidence& e, Id from, Id to, Tick at) {
    require(at >= now_ && people_.contains(to), "delivery");
    require(!e.until || now_ < e.until, "already expired");
    calendar_.push({at,Kind::mail,serial_++,to,e});
    auto k = e.key;
    journal_.push_back({3,k.episode,k.subject,Score(k.topic),from,to,at});
}
void Engine::send(Key k, Id recipient, Tick at) { schedule(ledger_.at(k),0,recipient,at); }
void Engine::relay(Key k, Id from, Id recipient, Tick at) {
    auto e = mind(from).record(k);
    require(e.has_value(), "unseen relay");
    schedule(*e,from,recipient,at);
}

void Engine::advance(Tick at) {
    require(at >= now_, "time reversal");
    while (!calendar_.empty() && calendar_.top().at <= at) {
        auto ev = calendar_.top();
        calendar_.pop();
        auto& person = people_.at(ev.to);
        const auto& e = ev.evidence;
        switch (ev.kind) {
        case Kind::expire:
            person.update(e,true);
            break;
        case Kind::mail: {
            if (e.until && e.until <= ev.at) break;
            auto it = person.watermark_.find(e.key);
            if (it != person.watermark_.end() && it->second >= e.revision) break;
            person.update(e,false);
            if (e.until) calendar_.push({e.until,Kind::expire,serial_++,ev.to,e});
            break;
        }
        case Kind::reply: {
            const auto& a = award(ev.ticket);
            const bool won = (a.winner == ev.to);
            if (person.receipts_.emplace(a.id, won).second) {
                auto& h = person.history_[a.judge];
                if (won) ++h.wins;
                else ++h.losses;
            }
            break;
        }
        }
    }
    now_ = at;
    journal_.push_back({4,at});
}

const Award& Engine::allocate(Id ticket, Id judge, std::span<const Bid> bids, int threshold) {
    require(ticket && !awards_.contains(ticket), "ticket id");
    const auto& evaluator = mind(judge);
    Award a{ticket,judge,0,now_,threshold,{}};
    std::vector<Score> cmd{5,ticket,judge,threshold};
    a.ranking.reserve(bids.size());
    for (Bid b : bids) {
        require(people_.contains(b.who) && b.who != judge, "bidder");
        a.ranking.push_back({b,evaluator.trust(b.who)});
    }
    std::sort(a.ranking.begin(),a.ranking.end(),
              [](auto& l, auto& r) { return l.bid.who < r.bid.who; });
    Score best = threshold;
    Id previous = 0;
    for (const auto& r : a.ranking) {
        require(r.bid.who != previous, "duplicate bid");
        previous = r.bid.who;
        if (r.total() >= threshold && (!a.winner || r.total() > best)) {
            a.winner = r.bid.who;
            best = r.total();
        }
        cmd.push_back(r.bid.who);
        cmd.push_back(r.bid.merit);
    }
    journal_.push_back(std::move(cmd));
    return awards_.emplace(ticket,std::move(a)).first->second;
}
void Engine::notify(Id ticket, Id recipient, Tick at) {
    const auto& a = award(ticket);
    bool eligible = false;
    if (a.assessment) {
        const auto& c = a.assessment->terms;
        eligible = recipient && (recipient==c.a.who || recipient==c.b.who || recipient==c.safe.who);
    } else {
        auto it = std::lower_bound(a.ranking.begin(),a.ranking.end(),recipient,
                               [](const Rank& r, Id id) { return r.bid.who < id; });
        eligible = it != a.ranking.end() && it->bid.who == recipient;
    }
    require(at >= now_ && eligible, "invalid receipt");
    calendar_.push({at,Kind::reply,serial_++,recipient,{},ticket});
    journal_.push_back({6,ticket,recipient,at});
}
} // namespace hne
