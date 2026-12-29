#include "cases.hpp"
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    using namespace cases;
    bool csv = argc == 2 && std::string_view(argv[1]) == "--csv";
    if (csv) std::cout << "voluntary,proof,reply,fee,score_a,score_b,winner,apply_a,apply_b,next,private_a,private_b\n";
    else std::cout << "魔法研究所 · 两人都交货，乙当时有权拒绝。下轮收益 12，报名费 5。\n";
    const char* names[] = {"空缺","甲","乙"};
    const char* proof[] = {"未出示","派单前","派单后"};
    for (Id who : {b,a}) for (auto t : {Proof::hidden,Proof::early,Proof::late})
        for (bool reply : {false,true}) for (Id fee=0; fee<=12; ++fee) {
            if (!csv && (who!=b || fee!=5)) continue;
            auto r = run(who,t,reply,fee);
            if (csv) {
                std::cout << who << ',' << int(t) << ',' << reply << ',' << fee << ','
                          << r.score_a << ',' << r.score_b << ',' << r.first << ','
                          << r.enters_a << ',' << r.enters_b << ',' << r.next << ','
                          << r.private_a << ',' << r.private_b << '\n';
                continue;
            }
            std::cout << proof[int(t)] << (reply ? "  已回信" : "  无回信")
                      << "  甲 " << r.score_a << " / 乙 " << r.score_b << "  首单 " << names[r.first]
                      << "  再报名 " << (r.enters_a ? "甲" : "  ") << (r.enters_b ? "乙" : "  ")
                      << "  次单 " << names[r.next] << '\n';
        }
    if (!csv) {
        auto r = run(b,Proof::early,true);
        std::cout << "独立对照 · 无人监督且都能拒绝，甲" << (r.private_a==1?"履约":"拒绝")
                  << "，乙" << (r.private_b==1?"履约":"拒绝") << "。\n";
        auto acts = courier(true);
        const char* action[] = {"无行动","送信","等待"};
        std::cout << "中军帐 · 目标离营。消息送达前，甲" << action[acts[0]]
                  << "。仅甲收到后，甲" << action[acts[1]] << "，乙" << action[acts[2]] << "。\n";
    }
}
