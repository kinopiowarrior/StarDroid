// This test uses the unmodified software compositor and the production GLES
// backend. The include path selects either the released or the updated tree.
#define main retained_gpu132_main
#include <native_gpu132.cpp>
#undef main
#include <map>
#include <set>

using Point = std::pair<int, int>;
using Anchors = std::map<Point, int>;
using Query = std::function<int(int,int)>;

struct Layout {
    const char* tileset;
    int left, top;
    std::array<std::vector<Point>, 3> variants;
};

// Approximate world anchors inferred from the three Android views in #29.
// The fixture supplies only these sites. It is not a copy of the retail map.
static const Layout views[] = {
    {"badlands", 4,84, {{
        {{28,87},{27,87},{7,88},{23,88},{25,90},{20,91},{26,91},{15,93},{17,93},{14,94},{10,94},{17,95}},
        {{6,87},{13,87},{29,89},{24,89},{23,89},{8,89},{8,90}},
        {{27,91},{24,92},{21,94}}
    }}},
    {"badlands", 4,73, {{
        {{17,75},{7,76},{24,77},{25,77},{17,78},{20,80},{28,81}},
        {{16,79},{25,80},{19,82},{15,83}},
        {{20,74},{22,75},{25,76},{21,77},{7,79},{26,80}}
    }}},
    {"platform", 66,116, {{
        {{73,121},{84,125}},
        {{83,119},{87,120},{78,120},{74,120},{78,121},{82,123},{85,124},{88,126},{82,126},{73,127}},
        {}
    }}}
};

static hd::TerrainFoliage scenery;
static Bytes render(const Query& query, bool accelerated, int x, int y, int w, int h, uint32_t tick=0) {
    Frame f(accelerated, true, w, h, h);
    hd::SceneScope scene(accelerated ? &gpu::scene() : nullptr);
    for (int row=0; row<h; ++row) f.write(0,row,w,0);
    scenery.draw(tick,x,y,query,f.detail,palette,wpe.data(),f.indexed.data(),f.pitch,w,h);
    return f.output();
}

static void scenario(const std::string& root, const Layout& view, bool previous) {
    scenery.load(root,view.tileset);
    need(scenery.enabled(),"scenery load failed");
    Anchors sites;
    for (int i=0; i<3; ++i) for (Point xy : view.variants[i]) sites[xy]=i;
    const auto query = [&](int x,int y) {
        auto it=sites.find({x,y});
        return it==sites.end() ? -1 : it->second;
    };
    const int x=view.left*32,y=view.top*32,w=28*32,h=12*32;
    const Bytes cpu=render(query,false,x,y,w,h);
    const auto n=scenery.last_draws();
    need(previous ? n==sites.size() : n*4<=sites.size(),"unexpected sample density");
    need(cpu==render(query,false,x,y,w,h,UINT32_MAX),"paper moved during replay");
    need(cpu==render(query,true,x,y,w,h),"CPU/GLES pixels disagree");
    need(scenery.last_draws()==n,"CPU/GLES counts disagree");
    std::cout<<view.tileset<<" "<<view.left<<","<<view.top<<" = "<<n<<"/"<<sites.size()<<"\n";
}

static void density(bool previous) {
    constexpr int size=128;
    std::set<Point> marks;
    const auto one=[](int x,int y){return x>=0 && y>=0 && x<size && y<size ? 3 : -1;};
    // A 32-pixel view draws exactly the centered mark, if any, on this tile.
    // The 8x8 batches confirm the same result without per-view thinning.
    const auto blank=render([](int,int){return -1;},false,0,0,256,256);
    for (int y=0; y<size; y+=8) for (int x=0; x<size; x+=8) {
        const auto data=render(one,false,x*32,y*32,256,256);
        const auto before=marks.size();
        for(int j=0;j<8;++j) for(int i=0;i<8;++i){
            bool present=false;
            for(int b=0;b<64&&!present;++b){
                const int start=((64*j+b)*512+i*64)*4;
                present=std::memcmp(data.data()+start,blank.data()+start,64*4)!=0;
            }
            if (present) marks.emplace(x+i,y+j);
        }
        need(marks.size()-before==scenery.last_draws(),"unexpected duplicate or missing pixels");
    }
    if (previous) need(marks.size()==size*size,"baseline mismatch");
    else {
        need(marks.size()>500 && marks.size()<820,"paper vanished or is too dense");
        for(auto [x,y]:marks) for(int j=-2;j<=2;++j) for(int i=-2;i<=2;++i)
            if(i||j) need(!marks.count({x+i,y+j}),"adjacent debris variants");
    }
    const auto [x,y]=*marks.lower_bound({size/2,0});
    const auto at=[&](int a,int b){return a==x && b==y ? 3 : -1;};
    for (int id=0;id<9;++id){
        render([=](int,int){return id;},false,0,0,256,256);
        const auto n=scenery.last_draws();
        if(id>=4) need(n==(id>=7?0:64),"changed nonpaper, empty or zero-density tile");
        else if(!previous)need(n<10,"single-variant mask bypassed spacing");
    }
    const auto a=render(at,false,x*32,y*32,32,32);
    need(scenery.last_draws()==1 && a==render(one,false,x*32,y*32,32,32),"neighbor eligibility moved a mark");
    const auto left=render(one,false,0,0,256,256);
    const auto right=render(one,false,13,11,256,256);
    for (int row=0;row<490;++row)
        need(!std::memcmp(left.data()+((row+22)*512+26)*4,right.data()+row*512*4,486*4),"camera drift");
    std::cout<<"mixed paper = "<<marks.size()<<"/"<<size*size<<"\n";
}

int main(int argc,char** argv) {
    try {
        need(argc==3,"usage: debris259 PACK previous|current");
        const bool previous=std::string(argv[2])=="previous";
        palette.prepare(wpe.data());
        Gpu132Egl egl;
        std::cout<<argv[2]<<" / "<<egl.renderer()<<"\n";
        for(const Layout& v:views) scenario(argv[1],v,previous);
        need(gpu::statistics().foliage_draws>0,"GLES path was not exercised");
        density(previous);
        gpu::release();
        std::cout<<"PASS "<<checks<<" checks\n";
    } catch(const std::exception& e) {
        std::cerr<<"FAIL "<<e.what()<<"\n";
        return 1;
    }
}

