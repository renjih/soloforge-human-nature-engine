#include "hne/engine.hpp"
#include <istream>
#include <ostream>
#include <sstream>
#include <locale>
#include <stdexcept>
#include <string>

namespace hne {
namespace {
[[noreturn]] void invalid() { throw std::invalid_argument("invalid HNE journal"); }
template<class T> T number(std::istream& in) {
    Score x;
    if (!(in >> x) || !std::in_range<T>(x)) invalid();
    return static_cast<T>(x);
}
}
void Engine::save(std::ostream& out) const {
    out << "HNE2\n";
    for (const auto& row : journal_) {
        for (std::size_t i = 0; i < row.size(); ++i) {
            if (i) out.put(' ');
            out << std::to_string(row[i]);
        }
        out.put('\n');
    }
    out << "END\n";
    if (!out) throw std::runtime_error("save failed");
}

Engine Engine::load(std::istream& in) {
    Engine result;
    std::string line;
    if (!std::getline(in,line) || (line != "HNE1" && line != "HNE2")) invalid();
    const bool legacy = line == "HNE1";
    while (std::getline(in,line)) {
        if (line == "END") {
            if (in.peek() != std::char_traits<char>::eof() || in.bad()) invalid();
            return result;
        }
        std::istringstream row(line);
        row.imbue(std::locale::classic());
        auto id = [&] { return number<Id>(row); };
        auto integer = [&] { return number<int>(row); };
        auto key = [&] {
            Id ep = id(), who = id(), topic = id();
            if (topic > unsigned(legacy ? Topic::reward : Topic::reward_rate)) invalid();
            return Key{ep,who,Topic(topic)};
        };
        auto op=id();
        if (legacy && op>6) invalid();
        switch (op) {
        case 1: {
            auto who = id();
            result.add(who,{integer(),integer(),integer(),integer(),integer()});
            break;
        }
        case 2: {
            auto k = key();
            auto flag = id();
            if (flag > 1 || k.topic==Topic::reward_rate) invalid();
            result.publish({k,flag == 1,id(),id(),id()});
            break;
        }
        case 3: {
            auto k = key();
            Id from = id(), to = id(), at = id();
            if (from) result.relay(k,from,to,at);
            else result.send(k,to,at);
            break;
        }
        case 4: result.advance(id()); break;
        case 5: {
            Id ticket = id(), judge = id();
            auto threshold = integer();
            std::vector<Bid> bids;
            while (row >> std::ws && !row.eof()) bids.push_back({id(),integer()});
            result.allocate(ticket,judge,bids,threshold);
            break;
        }
        case 6: {
            Id ticket = id(), to = id(), at = id();
            result.notify(ticket,to,at);
            break;
        }
        case 7: {
            Key k{id(),id(),Topic::reward_rate};
            result.publish({k,true,id(),id(),id(),{id(),id()}});
            break;
        }
        case 8: {
            Id ticket=id(), judge=id();
            Contract c{id(),id(),{id(),integer()},{id(),integer()},integer(),
                       {id(),integer()},{id(),id()}};
            result.allocate_contract(ticket,judge,c);
            break;
        }
        default: invalid();
        }
        row >> std::ws;
        if (!row.eof()) invalid();
    }
    invalid();
}
} // namespace hne
