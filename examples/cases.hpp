#pragma once
#include "hne/engine.hpp"
#include <array>

namespace cases {
using namespace hne;
constexpr Id a=1, b=2, guild=3;
constexpr std::array<Option,2> work{{
    {1,0,4,0,true}, {2,0,0,0,false,false,true}
}};
enum class Proof { hidden, early, late };
struct Result {
    Id first, next;
    Score score_a, score_b;
    bool enters_a, enters_b;
    Id private_a, private_b;
    bool operator==(const Result&) const = default;
};
inline Result run(Id voluntary, Proof when, bool reply, Id fee=5) {
    Engine e;
    e.add(a,{0,1,6}); // responds to a visible future opportunity
    e.add(b,{6,1,0}); // values the promise
    e.add(guild);
    for (Id who : {a,b}) {
        for (auto topic : {Topic::free_choice,Topic::observed,Topic::reward}) {
            Key key{10,who,topic};
            e.publish({key,topic != Topic::free_choice || who == voluntary,1});
            e.send(key,who,1);
            if (topic == Topic::free_choice && when != Proof::hidden)
                e.send(key,guild,when == Proof::early ? 2u : 4u);
        }
    }
    e.advance(1);
    for (Id who : {a,b}) {
        auto d = e.mind(who).choose({10,guild},work);
        // Host resolution: both have the equipment and can complete the action.
        Key outcome{10,who,Topic::kept};
        e.publish({outcome,d.choice == 1,1});
        e.send(outcome,guild,2);
    }
    e.advance(2);
    const std::array<Bid,2> bids{{{a,2},{b,1}}};
    const auto& award = e.allocate(20,guild,bids);
    if (reply) for (Id who : {a,b}) e.notify(20,who,3);
    e.advance(4);
    std::vector<Bid> applicants;
    auto enter = [&](Bid bid) {
        bool applies = e.mind(bid.who).history(guild).enter(12,fee);
        if (applies) applicants.push_back(bid);
        return applies;
    };
    bool ea = enter(bids[0]), eb = enter(bids[1]);
    auto next = e.allocate(21,guild,applicants).winner;
    // Counterfactual test on both people, including the person not selected.
    for (Id who : {a,b}) {
        Key right{30,who,Topic::free_choice};
        e.publish({right,true,1});
        e.send(right,who,5);
    }
    e.advance(5);
    return {award.winner,next,award.ranking[0].total(),award.ranking[1].total(),
            ea,eb,e.mind(a).choose({30,guild},work).choice,e.mind(b).choose({30,guild},work).choice};
}

inline std::array<Id,3> courier(bool gone) {
    Engine e;
    for (Id who : {a,b,guild}) e.add(who);
    const std::array<Option,2> moves{{{1,0,0,0,true,true},{2,1}}};
    Key location{40,guild,Topic::present};
    e.publish({location,!gone,1});
    e.send(location,a,2);
    e.send(location,b,4);
    auto act = [&](Id who) { return e.mind(who).choose({40,guild},moves).choice; };
    e.advance(1);
    auto before = act(a);
    e.advance(2);
    auto first = act(a), second = act(b);
    return {before,first,second};
}
} // namespace cases
