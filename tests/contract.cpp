#include "hne/engine.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
using namespace hne;
namespace {
constexpr Key policy{10,3,Topic::reward_rate};
constexpr Contract game{10,3,{1,0},{2,0},24,{4,18}};
int checks=0;
void verify(bool ok,int line) {
    if(!ok)throw std::runtime_error("contract test line "+std::to_string(line));
    ++checks;
}
#define CHECK(...) verify((__VA_ARGS__),__LINE__)
template<class F> void rejects(F f){
    try {f();} catch (const std::logic_error&) {++checks;return;}
    throw std::logic_error("expected rejection");
}
Engine base(bool known=true) {
    Engine e;
    for(Id i=1;i<=5;++i)e.add(i);
    for(Id p:{1,2}){
        Key kept{10,p,Topic::kept}, right{10,p,Topic::free_choice};
        e.publish({kept,true,1});e.send(kept,3,1);
        e.publish({right,p==1,1});e.send(right,3,known?1:4);
    }
    e.advance(1);
    return e;
}
std::string save(const Engine& e) {
    std::ostringstream out;
    e.save(out);
    return out.str();
}
Engine load(const std::string& input) {
    std::istringstream in(input);
    return Engine::load(in);
}
void proof(){
    auto e=base(false);
    e.publish({policy,true,1,0,3,{1,5}});e.send(policy,3,2);e.advance(2);
    const auto w=e.mind(3).assess(game);
    CHECK(w.best==18*w.mass && w.utility[0]==16*w.mass && w.utility[1]==16*w.mass);
    CHECK(w.winner==4 && w.proof_gain==2*w.mass);
    CHECK(!w.buy_proof({1,2},1) && w.buy_proof({501,1000},1));
    CHECK(!w.buy_proof({1,1},2) && !w.buy_proof({0,1},0));
    CHECK(e.allocate_contract(10,3,game).winner==4);
    e.notify(10,4,6);
    auto restored=load(save(e));
    for (auto* engine:{&e,&restored}) {
        engine->advance(4);
        const auto& after=*engine->allocate_contract(11,3,game).assessment;
        CHECK(after.winner==1 && after.proof_gain==0);
        CHECK(after.utility[0]==20*after.mass && after.utility[1]==12*after.mass);
        CHECK(engine->award(10).assessment==w && engine->award(10).winner==4);
        engine->notify(11,1,6);engine->notify(11,2,6);engine->notify(11,2,6);
        engine->advance(6);
        CHECK(engine->mind(4).receipt(10)==true && engine->mind(1).receipt(11)==true);
        CHECK(engine->mind(2).history(3)==History{0,1});
    }
    CHECK(save(e)==save(restored) && load(save(e)).award(11)==e.award(11));
    CHECK(load("HNE1\n1 1 4 1 1 1 10\nEND\n").mind(1).id()==1);
}
void privacy(){
    auto low=base(), high=base();
    low.publish({policy,true,1,0,3,{1,5}});
    high.publish({policy,true,1,0,3,{1,1}});
    for(auto* e:{&low,&high}){
        e->send(policy,5,2);e->advance(2);
        e->relay(policy,5,3,4);e->advance(3);
    }
    auto blind=low.mind(3).assess(game);
    CHECK(blind==high.mind(3).assess(game) && !blind.rate && blind.winner==4);
    low.advance(4);high.advance(4);
    CHECK(low.allocate_contract(1,3,game).winner==1 && high.mind(3).assess(game).winner==4);
    low.publish({policy,true,2,8,3,{1,1}});low.send(policy,3,6);
    low.relay(policy,5,3,9);
    low.advance(5);CHECK(low.mind(3).assess(game).winner==1);
    auto twin=load(save(low));
    for(auto* e:{&low,&twin}){
        e->advance(6); CHECK(e->allocate_contract(2,3,game).winner==4);
        CHECK(e->award(1).winner==1 && e->award(1).assessment->rate==Rate{1,5});
        e->advance(9);CHECK(!e->mind(3).assess(game).rate);
        e->publish({policy,true,3,0,3,{0,1}});e->send(policy,3,9);e->advance(9);
        CHECK(e->mind(3).assess(game).winner==1);
    }
    CHECK(save(low)==save(twin));
    Key personal{10,1,Topic::reward};
    auto e=base();
    e.publish({policy,true,1,0,3,{1,5}});e.send(policy,3,2);
    e.publish({personal,true,1});e.send(personal,1,2);e.advance(2);
    CHECK(e.mind(3).assess(game).winner==1);
    e.relay(personal,1,3,3);e.advance(3);
    CHECK(e.mind(3).assess(game).winner==4);
    e.publish({personal,false,2});e.send(personal,3,4);e.advance(4);
    auto certain=e.mind(3).assess(game);CHECK(certain.best==24*certain.mass);
}
void sweep(){
    auto e=base();
    // Independent analytic oracle for several priors, safe options and prices.
    Id rev=0;
    for(Id i=0;i<=1000;++i){
        e.publish({policy,true,++rev,0,3,{i,1000}});e.send(policy,3,1);e.advance(1);
        for(Id p:{1u,3u,5u,8u,9u})for(int fixed:{9,15,18,21}){
            auto c=game;c.prior={p,10};c.safe.merit=fixed;
            auto v=e.mind(3).assess(c);
            Score d=1000*p+i*(10-p);
            CHECK(v.fulfills[0]*d==v.mass*1000*p && v.fulfills[1]*10==v.mass*p);
            CHECK(v.winner==(24000*p>fixed*d ? 1u:4u));
            std::swap(c.a,c.b);
            CHECK(e.mind(3).assess(c).winner==v.winner);
        }
    }
    e.publish({policy,true,++rev,0,3,{1,3}});e.send(policy,3,1);e.advance(1);
    CHECK(e.mind(3).assess(game).winner==4);
    auto other=game;other.episode=11;
    CHECK(!e.mind(3).assess(other).rate);
    auto max=game;max.prior={999,1000};max.value=100000;max.a.merit=100000;
    CHECK(!e.mind(3).assess(max).buy_proof({999,1000},100000));
}
void failures(){
    auto e=base();
    auto before=save(e);
    rejects([&]{e.publish({policy,true,1,0,3,{2,1}});});
    rejects([&]{e.publish({policy,true,1,0,3,{0,0}});});
    rejects([&]{e.publish({policy,true,1,0,3,{1,1001}});});
    auto c=game;c.prior={0,0};rejects([&]{e.allocate_contract(1,3,c);});
    c=game;c.b=c.a;rejects([&]{e.allocate_contract(1,3,c);});
    c=game;c.a.merit=100001;rejects([&]{e.allocate_contract(1,3,c);});
    CHECK(save(e)==before);
    e.allocate_contract(1,3,game);
    rejects([&]{e.notify(1,5,2);});
    rejects([&]{e.allocate(1,3,{});});
    Key right{10,2,Topic::free_choice};
    e.publish({right,true,2});e.send(right,3,2);e.advance(2);
    rejects([&]{e.allocate_contract(2,3,game);});
    CHECK(e.allocate(2,3,{}).winner==0);
}
}
int main(){
    proof();privacy();sweep();failures();
    std::cout<<"Contract checks passed: "<<checks<<" including 20020 parameter combinations\n";
}
