#include "examples/cases.hpp"
#include <iostream>
using namespace cases;
int main(){
for(Id duty:{a,b})for(Id voluntary:{a,b})for(bool proof:{false,true}){
 Engine e; e.add(guild);
 for(Id p:{a,b}){
  e.add(p,p==duty?Profile{6,1,0}:Profile{0,1,6});
  for(auto t:{Topic::free_choice,Topic::observed,Topic::reward}){
   Key k{10,p,t};e.publish({k,t!=Topic::free_choice||p==voluntary,1});e.send(k,p,1);
   if(proof&&t==Topic::free_choice)e.send(k,guild,2);
  }
  Key k{30,p,Topic::free_choice};e.publish({k,true,1});e.send(k,p,3);
 }
 e.advance(1);
 for(Id p:{a,b}){
  auto act=e.mind(p).choose({10,guild},work).choice;
  if(act!=1)return 1;
  Key k{10,p,Topic::kept};e.publish({k,act==1,1});e.send(k,guild,2);
 }
 e.advance(2);
 const std::array<Bid,2> bids{{{a,2},{b,1}}};
 auto& r=e.allocate(20,guild,bids);e.advance(3);
 bool hit=e.mind(r.winner).choose({30,guild},work).choice==1;
 std::cout<<duty<<","<<voluntary<<","<<proof<<","<<r.ranking[0].total()<<","<<r.ranking[1].total()<<","<<r.winner<<","<<hit<<"\n";
}}
