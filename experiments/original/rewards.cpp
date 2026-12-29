#include "examples/cases.hpp"
#include <iostream>
using namespace cases;
int main() {
  for(int paid : {1,5}) {
    int n=0, chosen=0, hits=0, auto_hits=0, total=0, hidden=0;
    for(Id free : {a,b}) for(unsigned mask=0; mask<4; ++mask)
    for(int x=0; x<5; ++x) for(int y=0; y<5; ++y) {
      Engine e; e.add(guild); e.add(4);
      bool both=true;
      for(Id p : {a,b}) {
        // Cost 1, duty weight 0 or 2, bonus 2 only in rewarded states.
        e.add(p,{(mask & (1u<<(p-1))) ? 2:0,1,2});
        for(auto t : {Topic::free_choice, Topic::observed, Topic::reward}) {
          bool flag=t==Topic::free_choice ? p==free : t==Topic::observed || (p==a ? x : y)<paid;
          Key k{10,p,t};e.publish({k,flag,1});e.send(k,p,1);
          if(t==Topic::free_choice)e.send(k,guild,3);
        }
        Key right{30,p,Topic::free_choice};e.publish({right,true,1});e.send(right,p,4);
      }
      e.advance(1);
      const std::array<Option,2> opts{{{1,0,1,0,true},{2,0,0,0,false,false,true}}};
      for(Id p:{a,b}){
        bool kept=e.mind(p).choose({10,guild},opts).choice==1;
        both &= kept;
        Key k{10,p,Topic::kept};e.publish({k,kept,1});e.send(k,guild,2);
      }
      if(!both)continue;
      ++n;
      const std::array<Bid,3> bids{{{a,0},{b,0},{4,3}}};
      e.advance(2);
      if(e.allocate(1,guild,bids).winner==4)++hidden;
      e.advance(3);
      Id winner=e.allocate(2,guild,bids).winner;
      if(winner==free) ++chosen;
      e.advance(4);
      bool f=e.mind(free).choose({30,guild},opts).choice==1;
      bool g=e.mind(3-free).choose({30,guild},opts).choice==1;
      hits+=f; auto_hits+=g;
      total+=winner==4 ? 18 : 24*int(winner==free ? f : g);
    }
    std::cout << paid << "/5," << n << "," << hidden << "," << chosen << "," << hits << "," << auto_hits << "," << total << "," << double(total)/n << "\n";
    if (hidden!=n || chosen!=n || auto_hits*2!=n || hits!=100 || n!=(paid==1 ? 120 : 200) || total!=2400) return 1;
  }
}
