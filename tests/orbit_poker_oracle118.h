// Independent five-card poker oracle for Dead Man's Orbit QA.
// The map generator does not import this file. Cards encode rank first:
// 4*(rank-2)+suit, rank 2..14; suits 0..3.
#pragma once
#include <algorithm>
#include <array>
#include <stdexcept>
#include <vector>

namespace orbit_oracle118 {
struct hand_value {
    int category = 0; // high, pair, two pair, trips, straight, flush, full, four, straight flush, royal
    std::vector<int> tie;
    bool operator==(const hand_value& other) const {return category == other.category && tie == other.tie;}
};

inline hand_value evaluate(const std::array<int,5>& cards) {
    std::array<int,15> counts{};
    std::array<bool,52> seen{};
    std::vector<int> ranks;
    const int first_suit = cards[0] % 4;
    bool flush = true;
    for(int card: cards) {
        if(card < 0 || card >= 52 || seen[card]) throw std::invalid_argument("A poker hand requires five distinct cards in 0..51");
        seen[card] = true;
        const int rank = 2 + card / 4;
        ++counts[rank];
        ranks.push_back(rank);
        flush = flush && card % 4 == first_suit;
    }
    std::sort(ranks.begin(), ranks.end(), std::greater<int>());
    int straight_high = 0;
    if(std::adjacent_find(ranks.begin(), ranks.end()) == ranks.end()) {
        if(ranks.front() - ranks.back() == 4) straight_high = ranks.front();
        else if(ranks == std::vector<int>({14,5,4,3,2})) straight_high = 5;
    }
    std::vector<std::pair<int,int>> groups;
    for(int rank=14; rank>=2; --rank) if(counts[rank]) groups.push_back({counts[rank],rank});
    std::sort(groups.begin(), groups.end(), std::greater<std::pair<int,int>>());
    hand_value out;
    if(straight_high && flush) {
        out.category = straight_high == 14 ? 9 : 8;
        out.tie = {straight_high};
    } else if(groups[0].first == 4) {
        out.category = 7; out.tie = {groups[0].second,groups[1].second};
    } else if(groups[0].first == 3 && groups[1].first == 2) {
        out.category = 6; out.tie = {groups[0].second,groups[1].second};
    } else if(flush) {
        out.category = 5; out.tie = ranks;
    } else if(straight_high) {
        out.category = 4; out.tie = {straight_high};
    } else if(groups[0].first == 3) {
        out.category = 3;
        for(auto group:groups) out.tie.push_back(group.second);
    } else if(groups[0].first == 2 && groups[1].first == 2) {
        out.category = 2;
        for(auto group:groups) out.tie.push_back(group.second);
    } else if(groups[0].first == 2) {
        out.category = 1;
        for(auto group:groups) out.tie.push_back(group.second);
    } else {
        out.category = 0; out.tie = ranks;
    }
    return out;
}

inline unsigned holds(const std::array<int,5>& cards) {
    const auto value=evaluate(cards);
    if(value.category>=4) return 31;
    std::array<int,15> count{};std::array<int,4> suits{};
    for(int card:cards){++count[2+card/4];++suits[card%4];}
    unsigned keep=0;
    if(value.category>=1) {
        for(int i=0;i<5;++i)if(count[2+cards[i]/4]>=2)keep|=1u<<i;
        return keep;
    }
    for(int suit=0;suit<4;++suit)if(suits[suit]>=4){
        for(int i=0;i<5;++i)if(cards[i]%4==suit)keep|=1u<<i;
        return keep;
    }
    // Prefer a four-card straight draw over a lone high card. Highest run wins
    // ties; wheel uses Ace as1 only in that five-card window.
    for(int low=10;low>=1;--low){
        unsigned mask=0;
        for(int i=0;i<5;++i){int rank=2+cards[i]/4;if(low==1&&rank==14)rank=1;
            if(rank>=low&&rank<low+5)mask|=1u<<i;
        }
        if(__builtin_popcount(mask)==4)return mask;
    }
    // All visible values are equal for pair formation; retaining a high card
    // keeps a recognizable poker strategy without reading future random state.
    int best=0;for(int i=1;i<5;++i)if(cards[i]/4>cards[best]/4)best=i;
    return 1u<<best;
}
}
