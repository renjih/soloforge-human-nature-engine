#include "../examples/cases.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace hne;
using Clock = std::chrono::steady_clock;
using Series = std::vector<double>;
template<class F> void sample(Series& data, F fn) {
    auto start = Clock::now();
    fn();
    data.push_back(std::chrono::duration<double,std::micro>(Clock::now()-start).count());
}
void report(const char* label, Series series) {
    std::sort(series.begin(),series.end());
    std::cout << label << " median_us=" << series[series.size()/2]
              << " p95_us=" << series[(series.size()*95+99)/100-1] << '\n';
}
int main() {
    constexpr Id n=300, judge=n+1;
    Engine base;
    base.add(judge);
    std::vector<Bid> bids;
    for (Id i=1; i<=n; ++i) {
        base.add(i);
        bids.push_back({i,1});
        for (auto t : {Topic::kept,Topic::free_choice}) {
            Key k{1,i,t};
            base.publish({k,t==Topic::kept || i%2==0,1});
            base.send(k,judge,1);
            base.send(k,i,1);
        }
    }
    Series mail, choose, decide, lookup, save, load;
    std::size_t bytes = 0;
    std::uint64_t sum = 0;
    for (int iteration=0; iteration<101; ++iteration) {
        auto e=base;
        sample(mail,[&] { e.advance(1); });
        sample(choose,[&] {
            for (Id i=1; i<=n; ++i)
                sum += e.mind(i).choose({1,judge},cases::work).choice;
        });
        sample(decide,[&] { sum += e.allocate(1,judge,bids).winner; });
        sample(lookup,[&] {
            for (Id i=1; i<=n; ++i)
                sum += e.mind(judge).knows({1,i,Topic::free_choice}) == true;
        });
        std::stringstream buf;
        sample(save,[&] { e.save(buf); });
        bytes=buf.str().size();
        Engine restored;
        sample(load,[&] { restored=Engine::load(buf); });
        if (e.award(1)!=restored.award(1) || restored.award(1).winner!=2)
            throw std::logic_error("replay diverged");
    }
    if (sum!=101*(300+2+150)) throw std::logic_error("unexpected checksum");
    std::cout << "101 runs, 300 bidders + 1 judge, journal_bytes=" << bytes
              << ", checksum=" << sum << '\n';
    report("deliver_1200",mail);
    report("choose_300",choose);
    report("allocate_1_of_300",decide);
    report("lookup_300",lookup);
    report("save",save);
    report("load_replay",load);
}
