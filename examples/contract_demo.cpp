// A proof costs one unit even if it arrives late. Try changing the rate,
// delivery time or guaranteed alternative. No private type enters the award.
#include "hne/engine.hpp"
#include <iostream>

using namespace hne;
void run(Rate rate, Rate delivery, Tick actual_arrival) {
    Engine e;
    for (Id who : {1,2,3,4}) e.add(who);
    constexpr Id guild=3;
    Contract job{10,guild,{1,0},{2,0},24,{4,18}};
    Key policy{10,guild,Topic::reward_rate};
    e.publish({policy,true,1,0,guild,rate});
    e.send(policy,guild,1);
    for (Id p : {1,2}) {
        Key kept{10,p,Topic::kept};
        e.publish({kept,true,1});
        e.send(kept,guild,1);
        e.publish({{10,p,Topic::free_choice},p==1,1});
    }
    e.advance(1);
    const auto initial=e.mind(guild).assess(job);
    bool buy=initial.buy_proof(delivery,1);
    if (buy) for (Id p : {1,2})
        e.send({10,p,Topic::free_choice},guild,actual_arrival);
    e.advance(2);
    const auto& order=e.allocate_contract(20,guild,job);
    const auto& final=*order.assessment;
    std::cout<<"q="<<rate.num<<"/"<<rate.den<<"  on_time="<<delivery.num<<"/"<<delivery.den
             <<"  buy="<<buy<<"  winner="<<order.winner
             <<"  expected_net_at_award="<<double(final.best)/double(final.mass)-int(buy)<<'\n';
}
int main(){
    run({1,5},{1,1},2);
    run({1,5},{1,2},2);
    run({1,5},{3,4},3);
    run({1,1},{1,1},2);
}
