// Read the same columns that NativeResults consumes. Use the primary participant
// even when the fixture contains a second row or named campaign factions.
template<class G> static std::pair<unsigned,unsigned> totals243(G& g) {
    std::istringstream text(g.stats_text());
    std::string row;
    std::getline(text,row);
    while(std::getline(text,row)) {
        std::istringstream line(row);
        int cols[19];
        for(auto& value:cols) check(bool(line>>value),"Invalid results row");
        if(cols[16]==0) return {unsigned(cols[12]),unsigned(cols[13])};
    }
    throw std::runtime_error("Missing participant");
}
static int results243(char** argv) {
#include "compare236/init.inc"
    configure243(g,argv[3]);
    g.set_volume(0);
    for(int mode=0;mode<4;++mode) for(int kind=0;kind<8;++kind)
    for(int op=7;op<=9;++op) for(unsigned amount:{0u,1u,7u,99u,500u,15001u,0x7fffffffu,0x80000000u,0xffffffffu}) {
        g.scores[0]={};
        g.st.unit_score[0]=mode&1?160:0;
        g.st.building_score[0]=mode&1?280:0;
        g.score_kills[0]=mode&1?300:0;
        g.score_razings[0]=mode&1?450:0;
        execute(act(27,0,kind,amount,op));
        if(mode&2) {
            g.st.unit_score[0]+=70;g.st.building_score[0]+=95;
            g.score_kills[0]+=100;g.score_razings[0]+=75;
        }
        auto totals=totals243(g);
        printf("R %d %d %d %u %u %u\n",mode,kind,op,amount,totals.first,totals.second);
    }
    return 0;
}
