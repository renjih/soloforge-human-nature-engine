#include "hne/engine.hpp"
#include <algorithm>
#include <stdexcept>

namespace hne {
namespace {
void check_rate(Rate r) {
    if (!r.den || r.den>1000 || r.num>r.den) throw std::invalid_argument("rate");
}
void check_terms(const Contract& c, Id judge) {
    check_rate(c.prior);
    if (!c.episode || !c.issuer || !c.a.who || !c.b.who || c.a.who==c.b.who ||
        c.a.who==c.safe.who || c.b.who==c.safe.who || c.a.who==judge ||
        c.b.who==judge || c.safe.who==judge || (!c.safe.who && c.safe.merit) ||
        c.value<0 || c.value>100000) throw std::invalid_argument("contract");
    for (auto bid : {c.a,c.b,c.safe})
        if (bid.merit < -100000 || bid.merit > 100000) throw std::invalid_argument("utility");
}
struct Mass {
    Score n{};
    std::array<Score,2> success{};
    void add(Score weight, unsigned types) {
        n+=weight;
        if (types & 1u) success[0]+=weight;
        if (types & 2u) success[1]+=weight;
    }
    std::array<Score,2> values(const Contract& c) const {
        return {n*c.a.merit+success[0]*c.value, n*c.b.merit+success[1]*c.value};
    }
    std::pair<Score,Id> optimum(const Contract& c) const {
        auto [a,b]=values(c);
        Score safe=n*c.safe.merit;
        if (c.safe.who && safe>=std::max(a,b)) return {safe,c.safe.who};
        return {std::max(a,b),a==b ? std::min(c.a.who,c.b.who) : a>b ? c.a.who : c.b.who};
    }
};
} // namespace

Assessment Mind::assess(const Contract& c) const {
    check_terms(c,self_);
    auto policy=record({c.episode,c.issuer,Topic::reward_rate});
    std::optional<Rate> q;
    if (policy) q=policy->rate;
    const Score scale=q ? q->den : 1;
    const Id who[]={c.a.who,c.b.who};
    std::array<std::optional<bool>,2> free,kept,paid;
    for (unsigned i=0;i<2;++i) {
        free[i]=knows({c.episode,who[i],Topic::free_choice});
        kept[i]=knows({c.episode,who[i],Topic::kept});
        paid[i]=knows({c.episode,who[i],Topic::reward});
        if (q && ((paid[i]==true && q->num==0) || (paid[i]==false && q->num==q->den)))
            throw std::domain_error("payment contradicts policy");
    }
    // Marginalize over which worker was free and both private types. Forced
    // delivery is certain. For an incentive-dependent volunteer, integrate
    // out the unobserved payment. Unknown policy offers no positive signal.
    Mass total, by_free[2];
    for (unsigned f=0;f<2;++f) {
        if (free[f]==false || free[1-f]==true || kept[1-f]==false) continue;
        for (unsigned types=0;types<4;++types) {
            Score likelihood=scale;
            if (kept[f]) {
                if (types & (1u<<f)) likelihood=*kept[f] ? scale : 0;
                else if (paid[f]) likelihood=(*paid[f]==*kept[f]) ? scale : 0;
                else if (q) likelihood=*kept[f] ? q->num : scale-q->num;
            }
            Score weight=likelihood;
            for (unsigned i=0;i<2;++i)
                weight*=types & (1u<<i) ? c.prior.num : c.prior.den-c.prior.num;
            total.add(weight,types);
            by_free[f].add(weight,types);
        }
    }
    if (!total.n) throw std::domain_error("inconsistent contract evidence");
    auto [best,winner]=total.optimum(c);
    Score informed=by_free[0].optimum(c).first+by_free[1].optimum(c).first;
    return {c,q,winner,total.n,total.success,total.values(c),best,informed-best};
}

bool Assessment::buy_proof(Rate on_time, int fee) const {
    check_rate(on_time);
    if (fee<0 || fee>100000) throw std::invalid_argument("proof fee");
    // Fee is charged even if the proof arrives after the award.
    return proof_gain*on_time.num > mass*fee*on_time.den;
}

const Award& Engine::allocate_contract(Id ticket, Id judge, const Contract& c) {
    if (!ticket || awards_.contains(ticket) || !people_.contains(c.issuer) ||
        !people_.contains(c.a.who) || !people_.contains(c.b.who) ||
        (c.safe.who && !people_.contains(c.safe.who))) throw std::invalid_argument("participants/ticket");
    const auto result=mind(judge).assess(c);
    Award a{ticket,judge,result.winner,now_,0,{},result};
    journal_.push_back({8,ticket,judge,c.episode,c.issuer,c.a.who,c.a.merit,c.b.who,
                        c.b.merit,c.value,c.safe.who,c.safe.merit,c.prior.num,c.prior.den});
    return awards_.emplace(ticket,std::move(a)).first->second;
}
} // namespace hne
