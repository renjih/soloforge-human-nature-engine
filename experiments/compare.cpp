// Generate old behavior once, then evaluate both award policies on the same path.
// The two extra awards are probes: no notifications or changes to the workers.
#include "../examples/cases.hpp"
#include <iostream>
#include <stdexcept>
#include <string_view>
using namespace cases;
namespace {
void check(bool x) { if(!x) throw std::logic_error("experiment mismatch"); }
void announce(Engine& e, Rate q) {
    Key k{10,guild,Topic::reward_rate};
    e.publish({k,true,1,0,guild,q});
    e.send(k,guild,2);
}
void prepare(Engine& e, Id who, bool free, bool paid, bool proof) {
    for (Topic t : {Topic::free_choice,Topic::observed,Topic::reward}) {
        Key k{10,who,t};
        bool yes=t==Topic::free_choice ? free : t==Topic::observed || paid;
        e.publish({k,yes,1});
        e.send(k,who,1);
        if (proof && t==Topic::free_choice) e.send(k,guild,3);
    }
    Key next{30,who,Topic::free_choice};
    e.publish({next,true,1});
    e.send(next,who,4);
}
bool deliver(Engine& e, std::span<const Option> opts) {
    e.advance(1);
    bool both=true;
    for (Id p : {a,b}) {
        bool kept=e.mind(p).choose({10,guild},opts).choice==1;
        Key k{10,p,Topic::kept};
        e.publish({k,kept,1}); e.send(k,guild,2);
        both &= kept;
    }
    e.advance(2);
    return both;
}
void swap_roles(bool csv) {
    if(csv) std::cout<<"duty,free,proof,old_winner,new_winner,old_hit,new_hit,prob_a,prob_b\n";
    const std::array<Bid,2> bids{{{a,2},{b,1}}};
    const Contract c{10,guild,bids[0],bids[1],24};
    int hits[2][2]{};
    for(Id duty:{a,b}) for(Id free:{a,b}) for(bool proof:{false,true}) {
        Engine e; e.add(guild);
        for (Id p:{a,b}) {
            e.add(p,p==duty?Profile{6,1,0}:Profile{0,1,6});
            prepare(e,p,p==free,true,proof);
        }
        announce(e,{1,1}); // both were guaranteed a bonus
        check(deliver(e,work));
        e.advance(3);
        const auto old=e.allocate(20,guild,bids).winner;
        const auto& now=*e.allocate_contract(21,guild,c).assessment;
        e.advance(4);
        auto hit=[&](Id p) { return e.mind(p).choose({30,guild},work).choice==1; };
        hits[proof][0]+=hit(old);
        hits[proof][1]+=hit(now.winner);
        check(now.winner==a && old==(proof ? free : a));
        check(now.fulfills[0]*2==now.mass && now.fulfills[1]*2==now.mass);
        if(csv) std::cout<<duty<<','<<free<<','<<proof<<','<<old<<','<<now.winner
            <<','<<hit(old)<<','<<hit(now.winner)<<",0.5,0.5\n";
    }
    for(auto& h:hits) check(h[0]==2 && h[1]==2);
    if(!csv) std::cout<<"A: private hits without / with proof: v0.1 2/4, 2/4; v0.2 2/4, 2/4\n";
}
void rewards(bool csv) {
    if(csv) std::cout<<"paid_out_of_5,paths,both_kept,free_hits,forced_hits,old_free,new_free,new_safe,old_total,new_total,old_mean,new_mean\n";
    constexpr Id safe=4;
    const Contract c{10,guild,{a,0},{b,0},24,{safe,18}};
    const std::array<Bid,3> bids{{{a,0},{b,0},{safe,3}}};
    const std::array<Option,2> opts{{{1,0,1,0,true},{2,0,0,0,false,false,true}}};
    for(Id paid : {0u,1u,2u,3u,4u,5u}) {
        int n=0,old_total=0,new_total=0,old_free=0,new_free=0,new_safe=0,hits=0,forced=0;
        for(Id free:{a,b}) for(unsigned mask=0;mask<4;++mask)
        for(Id x=0;x<5;++x) for(Id y=0;y<5;++y) {
            Engine e; e.add(guild); e.add(safe);
            for(Id p:{a,b}) {
                e.add(p,{(mask & (1u<<(p-1))) ? 2:0,1,2});
                prepare(e,p,p==free,(p==a ? x : y)<paid,true);
            }
            announce(e,{paid,5});
            if(!deliver(e,opts))continue;
            ++n;
            check(e.allocate(1,guild,bids).winner==safe);
            check(e.allocate_contract(2,guild,c).winner==safe);
            e.advance(3);
            Id old=e.allocate(3,guild,bids).winner;
            Id now=e.allocate_contract(4,guild,c).winner;
            old_free+=old==free; new_free+=now==free; new_safe+=now==safe;
            e.advance(4);
            auto kept=[&](Id p){return e.mind(p).choose({30,guild},opts).choice==1;};
            hits+=kept(free); forced+=kept(3-free);
            auto payoff=[&](Id p){return p==safe ? 18 : 24*int(kept(p));};
            old_total+=payoff(old); new_total+=payoff(now);
        }
        // Independent oracle from ex post enumeration, not engine scores.
        check(n==100+20*int(paid) && hits==100 && forced*2==n && old_free==n);
        check(old_total==2400 && new_total==std::max(18*n,24*hits));
        check(new_free+new_safe==n && new_free==(24*hits>18*n ? n : 0));
        if(csv) std::cout<<paid<<",200,"<<n<<','<<hits<<','<<forced<<','<<old_free<<','
            <<new_free<<','<<new_safe<<','<<old_total<<','<<new_total<<','
            <<double(old_total)/n<<','<<double(new_total)/n<<'\n';
        else std::cout<<"B: q="<<paid<<"/5, both kept="<<n<<"/200, old="<<double(old_total)/n
            <<", new="<<double(new_total)/n<<", safe selections="<<new_safe<<'\n';
    }
}
}
int main(int argc,char** argv) {
    if(argc==1) {swap_roles(false); rewards(false); return 0;}
    if(argc==2 && std::string_view(argv[1])=="--swap") swap_roles(true);
    else if(argc==2 && std::string_view(argv[1])=="--rewards") rewards(true);
    else return 2;
}
