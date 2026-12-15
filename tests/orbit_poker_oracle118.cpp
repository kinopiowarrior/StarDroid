// Exhaustively validate the independent oracle used by the native map probes.
#include "orbit_poker_oracle118.h"
#include <iostream>
#include <numeric>

int main() {
    using namespace orbit_oracle118;
    std::array<unsigned long long,10> counts{};
    for(int a=0;a<48;++a)for(int b=a+1;b<49;++b)for(int c=b+1;c<50;++c)
        for(int d=c+1;d<51;++d)for(int e=d+1;e<52;++e)++counts[evaluate({a,b,c,d,e}).category];
    // Combinatorial rank counts, calculated independently from evaluator logic.
    const std::array<unsigned long long,10> expected={1302540,1098240,123552,54912,10200,5108,3744,624,36,4};
    if(counts!=expected){std::cerr<<"Independent poker distribution failed\n";return 1;}
    bool rejected=false;try{evaluate({0,1,2,3,3});}catch(const std::invalid_argument&){rejected=true;}
    if(!rejected){std::cerr<<"Duplicate card was accepted\n";return 1;}
    std::cout<<"RESULT {\"passed\":true,\"hands\":"<<std::accumulate(counts.begin(),counts.end(),0ull)<<",\"categories\":[";
    for(int i=0;i<10;++i){if(i)std::cout<<',';std::cout<<counts[i];}
    std::cout<<"],\"duplicateRejected\":true}\n";
}
