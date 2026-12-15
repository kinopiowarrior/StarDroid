#pragma once
namespace action_rate198 {
inline bool counted(unsigned op){
    return (op>=9 && op<=12) || (op>=19 && op<=21) || (op>=24 && op<=54 && op!=36)
        || op==90 || (op>=96 && op<=101) || op==106 || (op>=200 && op<=205);
}
inline double decay(int frames,int ms){return std::exp(-double(frames)*ms/45000.0);}
inline int apm(double counter,int frames,int ms){
    return int(counter/(0.75*std::max(0.01,1.0-decay(frames+1,ms))));
}
class Local {
    double counter=0;
    int last=0,elapsed=0;
public:
    void reset(){counter=0;last=elapsed=0;}
    void advance(const uint8_t* input,size_t length){
        unsigned actions=0;
        for(size_t p=0;p+2<=length;){
            auto n=unsigned(input[p])+(unsigned(input[p+1])<<8);p+=2;
            if(!n || n>length-p)break;
            actions+=counted(input[p]);p+=n;
        }
        if(actions){counter=counter*decay(elapsed-last,42)+actions;last=elapsed;}
        ++elapsed;
    }
    int value() const{return apm(counter*decay(elapsed-last,42),elapsed,42);}
    int frames() const{return elapsed;}
};
}
