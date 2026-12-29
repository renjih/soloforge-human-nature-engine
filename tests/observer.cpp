// Repeat the two routes and prior range from the Aithena observer experiment.
// Our output is eligibility for an award, not Aithena's contact boundary.
#include "hne/engine.hpp"
#include <array>
#include <iostream>
#include <stdexcept>
using namespace hne;
struct Stage {
    Score trust;
    bool eligible;
    bool operator==(const Stage&) const = default;
};
std::array<Stage,3> probe(int prior, bool relay, bool timely) {
    Engine e;
    e.add(1); e.add(2); e.add(3);
    const Key notice{1,1,Topic::timely_notice};
    e.publish({notice,timely,1,0,2});
    // C knows that A could decline and missed the job; notice is still private.
    for (auto t : {Topic::kept, Topic::free_choice}) {
        Key k{1,1,t};
        e.publish({k,t==Topic::free_choice,1,0,relay ? 1u : 2u});
        if (relay) {
            e.send(k,1,1);
            e.advance(1);
            e.relay(k,1,3,4);
        } else e.send(k,3,4);
    }
    e.send(notice,3,5);
    std::array<Stage,3> results{};
    std::array<Bid,1> bid{{{1,prior}}};
    for (Id time : {4,5,6}) {
        if (time==6) { // a correction sent twice cannot apply twice
            e.publish({notice,false,2,0,2});
            e.send(notice,3,6);
            e.send(notice,3,6);
        }
        e.advance(time);
        results[time-4]={e.mind(3).trust(1),e.allocate(time,3,bid,-60).winner==1};
    }
    if (e.award(4).winner!=(prior>=-60 ? 1u : 0u)) throw std::logic_error("retroactive award");
    return results;
}
int main() {
    for (bool relay : {false,true}) {
        int hidden=0, visible=0, corrected=0;
        for (int prior=-90; prior<=90; ++prior) {
            auto x=probe(prior,relay,true), y=probe(prior,relay,false);
            hidden += x[0]!=y[0];
            visible += x[1].eligible!=y[1].eligible;
            corrected += x[2]!=y[2];
            if (x[0].trust || y[0].trust || x[1].trust!=-4 || y[1].trust ||
                x[2].trust || y[2].trust || x[1].eligible!=(prior>=-56) ||
                y[1].eligible!=(prior>=-60) || x[2]!=x[0] || y[2]!=y[0])
                throw std::logic_error("observer mismatch");
        }
        if (hidden || visible!=4 || corrected) throw std::logic_error("unexpected differences");
        std::cout << (relay?"relay":"direct") << ": 181 pairs, hidden differences=" << hidden
                  << ", visible eligibility flips=" << visible
                  << ", corrected differences=" << corrected << '\n';
    }
}
