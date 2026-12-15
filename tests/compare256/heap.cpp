#include <vector>
#include <array>
#include <iostream>
#include <cstddef>
using std::size_t;
template<class T>using a_vector=std::vector<T>;
struct Jobs {
#include "../../native/campaign_heap256.h"
};
int main(){
    a_vector<Jobs::job256> q;
    int count;
    while(std::cin>>count){
        for(int i=0;i<count;++i){
            int priority;
            if(!(std::cin>>priority))return 1;
            Jobs::campaign_push256(q,{i,priority});
        }
        while(!q.empty()){
            std::cout<<q.front().type<<' ';
            Jobs::campaign_pop256(q);
        }
        std::cout<<'\n';
    }
}
