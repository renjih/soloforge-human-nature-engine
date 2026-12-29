#pragma once
#include <compare>
#include <functional>
#include <cstdint>
#include <iosfwd>
#include <map>
#include <optional>
#include <queue>
#include <span>
#include <utility>
#include <vector>

namespace hne {
using Id = std::uint32_t; // 0 is reserved for "no winner" / "no counterpart"
using Tick = std::uint32_t;
using Score = std::int64_t;

enum class Topic : unsigned { kept, free_choice, timely_notice, present, observed, reward };
struct Key {
    Id episode, subject;
    Topic topic;
    auto operator<=>(const Key&) const = default;
};
struct Evidence {
    Key key;
    bool yes;
    Id revision;           // increasing within the same key
    Tick until = 0;        // exclusive, 0 = permanent
    Id source = 0;         // 0 = host record
    bool operator==(const Evidence&) const = default;
};
struct Profile {
    int duty = 4, caution = 1, ambition = 1, affinity = 1;
    int danger_limit = 10;
};
struct Option {
    Id id;
    int gain = 0, effort = 0, risk = 0;
    bool honors = false;   // fulfills the current commitment
    bool needs_presence = false, needs_refusal_right = false;
};
struct Situation {
    Id episode, other;
    int energy = 10, pressure = 0;
    bool committed = true;
};
enum class Block { none, exhausted, danger, absent, no_right };
struct Reason {
    Id id = 0;
    Block block = Block::none;
    Score immediate = 0, safety = 0, obligation = 0, relation = 0, prospect = 0;
    Score total() const { return immediate + safety + obligation + relation + prospect; }
    bool operator==(const Reason&) const = default;
};
struct Decision {
    Id choice = 0; // may have no admissible option
    std::vector<Reason> reasons;
    bool operator==(const Decision&) const = default;
};
struct Bid {
    Id who;
    int merit; // publicly quoted net value, excluding local trust
    bool operator==(const Bid&) const = default;
};
struct Rank {
    Bid bid;
    Score trust;
    Score total() const { return bid.merit + trust; }
    bool operator==(const Rank&) const = default;
};
struct Award {
    Id id, judge, winner;
    Tick at;
    Score threshold;
    std::vector<Rank> ranking;
    bool operator==(const Award&) const = default;
};
struct History {
    std::uint64_t wins = 0, losses = 0;
    // Beta(1,1) estimate. Strictly positive expected surplus; ties abstain.
    bool enter(Id prize, Id fee) const {
        return (wins + 1) * prize > (wins + losses + 2) * fee;
    }
    bool operator==(const History&) const = default;
};

// The policy gets one private view, never the world's ledger or the calendar.
class Mind {
public:
    Id id() const { return self_; }
    std::optional<Evidence> record(Key) const;
    std::optional<bool> knows(Key) const;
    int attribution(Id episode, Id subject) const;
    Score trust(Id subject) const;
    History history(Id judge) const;
    std::optional<bool> receipt(Id award) const;
    Decision choose(Situation, std::span<const Option>) const;
private:
    friend class Engine;
    Id self_{};
    Profile profile_{};
    std::map<Key, Evidence> visible_;
    std::map<Key, Id> watermark_; // expiry never resurrects an older report
    std::map<Id, Score> trust_;
    std::map<Id, History> history_;
    std::map<Id, bool> receipts_;
    void update(const Evidence&, bool expiry);
};

class Engine {
public:
    Tick now() const { return now_; }
    void add(Id, Profile = {});
    const Mind& mind(Id) const;
    void publish(Evidence); // recording a fact does not deliver it
    void send(Key, Id recipient, Tick at); // snapshots the current host revision
    void relay(Key, Id from, Id recipient, Tick at); // only what from has seen
    void advance(Tick); // inclusive, including messages scheduled for now
    const Award& allocate(Id ticket, Id judge, std::span<const Bid>, int threshold = 0);
    const Award& award(Id ticket) const;
    void notify(Id ticket, Id recipient, Tick at); // addressed yes/no only
    // Text command journal includes pending work. For trusted local saves.
    void save(std::ostream&) const;
    static Engine load(std::istream&);
private:
    enum class Kind : unsigned { expire, mail, reply };
    struct Event {
        Tick at;
        Kind kind;
        std::uint64_t serial;
        Id to;
        Evidence evidence{};
        Id ticket = 0;
        bool operator>(const Event&) const;
    };
    Tick now_{};
    std::uint64_t serial_{};
    std::map<Id, Mind> people_;
    std::map<Key, Evidence> ledger_;
    std::map<Id, Award> awards_;
    std::priority_queue<Event, std::vector<Event>, std::greater<Event>> calendar_;
    std::vector<std::vector<Score>> journal_;
    void schedule(const Evidence&, Id from, Id to, Tick at);
};
} // namespace hne
