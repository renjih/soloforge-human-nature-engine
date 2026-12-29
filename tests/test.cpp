#include "../examples/cases.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
using namespace hne;
namespace {
int checks = 0;
void check(bool ok, int line) {
    if (!ok) throw std::logic_error("failed test line " + std::to_string(line));
    ++checks;
}
#define CHECK(...) check((__VA_ARGS__), __LINE__)
template<class F> void rejects(F f) {
    try { f(); }
    catch (const std::logic_error&) { ++checks; return; }
    throw std::logic_error("accepted invalid command");
}
Engine setup() {
    Engine e;
    for (Id id=1; id<=4; ++id) e.add(id);
    return e;
}
std::string save(const Engine& e) {
    std::ostringstream out;
    e.save(out);
    return out.str();
}
Engine restore(const std::string& s) {
    std::istringstream in(s);
    return Engine::load(in);
}
void evidence_grid() {
    // Ternary evidence: absent / explicit no / explicit yes. All delivery orders.
    for (int result=0; result<3; ++result) for (int free=0; free<3; ++free)
    for (int notice=0; notice<3; ++notice) {
        int status[] = {result,free,notice};
        std::array<int,3> order{0,1,2};
        do {
            auto e = setup();
            for (auto i : order) {
                Key k{1,1,Topic(i)};
                e.publish({k,status[i]==2,1});
                if (status[i]) {
                    e.send(k,3,1);
                    e.send(k,3,1);
                    e.send(k,1,1);
                }
            }
            e.advance(1);
            int expected = free!=2 ? 0 : result==2 ? 4 : (result==1 && notice==2 ? -4 : 0);
            CHECK(e.mind(3).trust(1)==expected);
            CHECK(e.mind(3).trust(2)==0 && e.mind(3).trust(3)==0);
            CHECK(e.mind(1).trust(1)==0 && e.mind(4).trust(1)==0);
        } while (std::next_permutation(order.begin(),order.end()));
    }
}
void hidden_notice() {
    std::array<Score,2> before{}, after{};
    for (int timely : {0,1}) {
        auto e = setup();
        for (auto t : {Topic::kept, Topic::free_choice, Topic::timely_notice}) {
            Key k{1,1,t};
            bool yes = t==Topic::timely_notice ? timely!=0 : t==Topic::free_choice;
            e.publish({k,yes,1});
            e.send(k,3,t==Topic::timely_notice ? 2u : 1u);
        }
        e.advance(1);
        before[timely] = e.mind(3).trust(1);
        e.advance(2);
        after[timely] = e.mind(3).trust(1);
    }
    CHECK(before[0]==before[1] && before[0]==0);
    CHECK(after[0]==0 && after[1]==-4);
}
void versions() {
    auto e=setup();
    Key k{1,1,Topic::kept};
    for (auto t : {Topic::free_choice,Topic::timely_notice}) {
        e.publish({{1,1,t},true,1});
        e.send({1,1,t},3,1);
    }
    e.publish({k,true,1,8,2});
    e.send(k,3,1);
    e.send(k,3,7);
    e.advance(1);
    CHECK(e.mind(3).trust(1)==4);
    e.publish({k,false,2,5,1});
    e.send(k,3,3);
    e.relay(k,3,4,4);
    e.relay(k,3,4,8);
    rejects([&]{e.relay(k,2,4,4);});
    e.advance(4);
    CHECK(e.mind(3).trust(1)==-4);
    CHECK(e.mind(4).record(k)->source==2 && e.mind(4).knows(k)==true);
    e.advance(7);
    CHECK(e.mind(3).trust(1)==0 && !e.mind(3).knows(k).has_value());
    e.publish({k,true,3});
    e.send(k,4,7);
    e.advance(8);
    CHECK(e.mind(4).record(k)->revision==3);
    CHECK(e.mind(3).trust(1)==0);
    auto l=setup();
    l.publish({k,true,1,4});
    l.send(k,2,4);
    l.advance(4);
    CHECK(!l.mind(2).knows(k));
}
void choices() {
    using namespace cases;
    CHECK(courier(false)==std::array<Id,3>{1,1,1});
    CHECK(courier(true)==std::array<Id,3>{1,2,1});
    auto e=setup();
    auto& p=e.mind(1);
    const Key k{9,2,Topic::present};
    std::array<Option,4> opts{{{4,9,11},{3,9,0,11},{2,0,0,0,true,true},{1,1}}};
    auto d=p.choose({9,2},opts);
    CHECK(d.choice==2 && d.reasons[0].block==Block::exhausted && d.reasons[1].block==Block::danger);
    e.publish({k,false,1});
    CHECK(d==p.choose({9,2},opts));
    e.send(k,1,0);
    e.advance(0);
    CHECK(p.choose({9,2},opts).choice==1);
    e.publish({k,true,2});
    e.send(k,1,1);
    e.advance(1);
    CHECK(p.choose({9,2},opts)==d);
    CHECK(p.choose({9,2,10,4},opts).choice==1);
    CHECK(p.choose({9,2,10,0,false},opts).choice==1);
    CHECK(p.choose({9,2},{}).choice==0);
    CHECK(p.choose({9,2},std::span(opts).first(2)).choice==0);
    std::reverse(opts.begin(),opts.end());
    CHECK(p.choose({9,2},opts).choice==2);
    for (auto t : {Topic::kept,Topic::free_choice}) {
        e.publish({{10,2,t},true,1});
        e.send({10,2,t},1,2);
    }
    e.advance(2);
    CHECK(p.choose({9,2,10,4},opts).choice==2);
    CHECK(e.mind(4).choose({9,2,10,4},opts).choice==1);
    std::array<Option,2> tie{{{4,1},{3,1}}};
    CHECK(p.choose({9,2},tie).choice==3);
    tie[0].id=3;
    rejects([&]{p.choose({9,2},tie);});
}
void paired() {
    using namespace cases;
    for (Id person : {a,b}) for (Proof when : {Proof::early,Proof::late,Proof::hidden})
    for (bool back : {false,true}) for (Id fee=0; fee<=12; ++fee) {
        auto r=run(person,when,back,fee);
        Id first=when==Proof::early ? person : a;
        auto applies=[&](Id who){ return fee < (!back ? 6u : first==who ? 8u : 4u); };
        Id next=0;
        if (applies(a)) next=a;
        if (applies(b) && (!next || (when!=Proof::hidden && person==b))) next=b;
        CHECK(r.first==first && r.next==next);
        CHECK(r.enters_a==applies(a) && r.enters_b==applies(b));
        CHECK(r.private_a==2 && r.private_b==1);
        if (when==Proof::hidden) CHECK(r==run(3-person,when,back,fee));
    }
    // Both fulfill when voluntary under observation. Remove only the expected reward.
    Engine e;
    e.add(1,{0,1,6}); e.add(2);
    for (auto t : {Topic::observed,Topic::reward,Topic::free_choice}) {
        e.publish({{1,1,t},true,1});
        e.send({1,1,t},1,0);
    }
    e.advance(0);
    CHECK(e.mind(1).choose({1,2},work).choice==1);
    Key k{1,1,Topic::reward};
    e.publish({k,false,2});
    e.send(k,1,2);
    e.advance(1);
    CHECK(e.mind(1).choose({1,2},work).choice==1);
    e.advance(2);
    CHECK(e.mind(1).choose({1,2},work).choice==2);
}
void journal() {
    auto e=setup();
    std::array<Bid,2> bids{{{2,0},{1,0}}};
    Key k{2,2,Topic::kept}, f{2,2,Topic::free_choice};
    e.publish({k,true,1,10}); e.publish({f,true,1});
    e.send(k,4,1); e.send(f,3,3);
    e.advance(1);
    e.relay(k,4,3,3);
    e.publish({k,false,2});
    CHECK(e.allocate(1,3,bids).winner==1);
    e.notify(1,2,4); e.notify(1,2,5);
    CHECK(e.allocate(2,3,{}).winner==0);
    CHECK(e.allocate(3,3,bids,1).winner==0);
    auto twin=restore(save(e));
    CHECK(save(twin)==save(e));
    for (auto* world : {&e,&twin}) {
        world->advance(3);
        CHECK(world->award(1).winner==1);
        CHECK(world->allocate(4,3,bids).winner==2);
        CHECK(!world->mind(2).receipt(1).has_value());
        world->advance(5);
        CHECK(world->mind(2).history(3)==History{0,1});
        CHECK(world->mind(2).receipt(1)==false && !world->mind(1).receipt(1).has_value());
        CHECK(world->mind(2).history(4)==History{});
        world->advance(10);
        CHECK(world->mind(3).trust(2)==0 && world->award(4).winner==2);
    }
    CHECK(save(e)==save(twin));
    CHECK(restore(save(e)).award(4)==e.award(4));
    auto old=save(e);
    rejects([&]{e.add(1);}); rejects([&]{e.add(0);});
    rejects([&]{e.add(5,{-1});}); rejects([&]{e.advance(9);});
    rejects([&]{e.publish({k,true,2});}); rejects([&]{e.send(k,8,11);});
    rejects([&]{e.allocate(1,3,bids);}); rejects([&]{e.notify(1,4,11);});
    bids[0].who=1;
    rejects([&]{e.allocate(5,3,bids);});
    CHECK(save(e)==old);
    for (auto bad : {"", "HNE1\n", "HNE1\n9\nEND\n", "HNE1\n4 -1\nEND\n",
                     "HNE1\n4 10 5\nEND\n", "HNE1\n4 4294967296\nEND\n", "HNE1\nEND\nX"})
        rejects([&]{restore(bad);});
}
}
int main() {
    evidence_grid(); hidden_notice(); versions(); choices(); paired(); journal();
    std::cout << "PASS: " << checks << " assertions, including 162 evidence/order cases and 156 intervention cases\n";
}
