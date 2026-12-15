// Actual Agent of the Swarm save/fog regression. Original archives stay external.
// GPU routing is measured with a recording SceneSink; GLES pixels are a separate gate.
#include "runtime.cpp"
#include <fstream>
#include <iostream>
#include <map>

using namespace bwgame;

static void need(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

static void verify_retail_darkness() {
    for(const char* name:{"badlands","platform","install","ashworld","jungle","desert","ice","twilight"}) {
        a_vector<uint8_t> darkBytes,palette;
        g_ui->load_data_file(darkBytes,format("Tileset/%s/dark.pcx",name));
        g_ui->load_data_file(palette,format("Tileset/%s.wpe",name));
        const auto dark=load_pcx_data(darkBytes);
        need(dark.width==256&&dark.height==32&&palette.size()==1024,"Invalid retail darkness assets");
        const auto first=dark.data[0];
        const bool uniform=std::all_of(dark.data.begin(),dark.data.begin()+256,[=](uint8_t v){return v==first;});
        need(uniform&&first==0,"Retail fully dark fog is not uniform index zero");
        need(palette[0]==0&&palette[1]==0&&palette[2]==0,"Retail fully dark fog is not black");
        std::array<bool,256> row18{};
        for(size_t x=0;x<256;++x)row18[dark.data[18*256+x]]=true;
        std::cout << "TABLE {\"tileset\":\"" << name << "\",\"row0Uniform\":true,\"row0Index\":0,\"row0Black\":true,\"row18DistinctIndices\":"
                  << std::count(row18.begin(),row18.end(),true) << "}\n";
    }
}

struct FogState { size_t frozen=0, trusted=0, shadows=0, untrusted=0, overlapping=0; };
static FogState sample(const char* phase) {
    const int viewer = g_ui->fog_player;
    const unsigned mask = 1u << viewer;
    size_t visible = 0, explored_only = 0, shroud = 0;
    for (const auto& tile : g_ui->st.tiles) {
        if (!(tile.visible & mask)) ++visible;
        else if (!(tile.explored & mask)) ++explored_only;
        else ++shroud;
    }
    size_t revealers = 0, all_units = 0, persistent = 0, frozen = 0;
    size_t frozen_snapshots = 0, frozen_trusted_hd = 0, snapshots = 0, trusted_hd = 0;
    size_t frozen_shadows = 0, untrusted_shadows = 0, overlapping_untrusted_shadows = 0;
    std::vector<rect> shadow_rects;
    std::map<int, size_t> frozen_types;
    std::vector<const unit_t*> frozen_units;
    for (auto* u : ptr(g_ui->st.map_revealer_units)) { (void)u; ++revealers; }
    for (const auto& snap : g_ui->fog_snapshots) if (snap.valid) {
        ++snapshots;
        if (snap.observed.type) ++trusted_hd;
    }
    for (int owner = 0; owner < 12; ++owner) for (auto* u : ptr(g_ui->st.player_units[owner])) {
        ++all_units;
        if (!u->sprite || !g_ui->unit_persists_in_fog(u)) continue;
        ++persistent;
        if (!g_ui->unit_frozen_by_fog(u)) continue;
        ++frozen;
        frozen_units.push_back(u);
        ++frozen_types[int(u->unit_type->id)];
        const auto index = size_t(u->sprite->index);
        if (index >= g_ui->fog_snapshots.size()) continue;
        const auto& snap = g_ui->fog_snapshots[index];
        if (snap.valid) {
            ++frozen_snapshots;
            if (snap.observed.type) ++frozen_trusted_hd;
            for (const auto& image : snap.images) if (image.modifier == 10) {
                ++frozen_shadows;
                if (!snap.observed.type) {
                    ++untrusted_shadows;
                    auto projected = image;
                    projected.sprite = u->sprite;
                    const auto pos = g_ui->get_image_map_position(&projected) - g_ui->screen_pos;
                    const auto& frame = projected.grp->frame_at105(projected.frame_index);
                    const int right = pos.x + int(frame.size.x), bottom = pos.y + int(frame.size.y);
                    if (frame.size.x && frame.size.y && pos.x < int(g_ui->screen_width)
                        && pos.y < int(g_ui->screen_height) && right > 0 && bottom > 0) {
                        ++overlapping_untrusted_shadows;
                        shadow_rects.push_back({xy(std::max(0,pos.x),std::max(0,pos.y)),
                                                xy(std::min(int(g_ui->screen_width),right),
                                                   std::min(int(g_ui->screen_height),bottom))});
                    }
                }
            }
        }
    }
    std::cout << "SAMPLE {\"phase\":\"" << phase << "\",\"frame\":" << g_ui->st.current_frame
              << ",\"viewer\":" << viewer << ",\"tileWidth\":" << g_ui->game_st.map_tile_width
              << ",\"tileHeight\":" << g_ui->game_st.map_tile_height
              << ",\"cameraX\":" << g_ui->screen_pos.x << ",\"cameraY\":" << g_ui->screen_pos.y
              << ",\"visibleTiles\":" << visible << ",\"exploredFogTiles\":" << explored_only
              << ",\"shroudTiles\":" << shroud << ",\"mapRevealers\":" << revealers
              << ",\"allUnits\":" << all_units << ",\"persistentUnits\":" << persistent
              << ",\"frozenUnits\":" << frozen << ",\"frozenSnapshots\":" << frozen_snapshots
              << ",\"frozenTrustedHdSnapshots\":" << frozen_trusted_hd
              << ",\"frozenShadowImages\":" << frozen_shadows
              << ",\"untrustedFrozenShadowImages\":" << untrusted_shadows
              << ",\"overlappingUntrustedShadowImages\":" << overlapping_untrusted_shadows
              << ",\"logicalWidth\":" << g_ui->screen_width << ",\"logicalHeight\":" << g_ui->screen_height
              << ",\"allSnapshots\":" << snapshots << ",\"trustedHdSnapshots\":" << trusted_hd
              << ",\"hdPaletteActive\":" << (g_ui->hd2_palette.ready ? "true" : "false")
              << ",\"frozenTypes\":{";
    bool first = true;
    for (const auto& row : frozen_types) {
        if (!first) std::cout << ',';
        first = false;
        std::cout << '"' << row.first << "\":" << row.second;
    }
    std::cout << "},\"frozenUnitDetails\":[";
    first = true;
    for (const auto* u : frozen_units) {
        if (!first) std::cout << ',';
        first = false;
        const auto& snap = g_ui->fog_snapshots.at(size_t(u->sprite->index));
        size_t shadows = 0;
        for (const auto& image : snap.images) if (image.modifier == 10) ++shadows;
        std::cout << "{\"type\":" << int(u->unit_type->id) << ",\"owner\":" << int(u->owner)
                  << ",\"x\":" << u->sprite->position.x << ",\"y\":" << u->sprite->position.y
                  << ",\"snapshot\":" << (snap.valid ? "true" : "false")
                  << ",\"trustedHd\":" << (snap.observed.type ? "true" : "false")
                  << ",\"shadowImages\":" << shadows << '}';
    }
    std::cout << "],\"untrustedShadowScreenRects\":[";
    first = true;
    for (const auto& box : shadow_rects) {
        if (!first) std::cout << ',';
        first = false;
        std::cout << '[' << box.from.x << ',' << box.from.y << ',' << box.to.x << ',' << box.to.y << ']';
    }
    std::cout << "]}\n";
    return {frozen_snapshots, frozen_trusted_hd, frozen_shadows, untrusted_shadows, overlapping_untrusted_shadows};
}

namespace hd=stardroid::remastered::live;
struct MissionScene:hd::SceneSink {
    bool accepted;
    size_t shadows=0, syncs=0, maskDecodes=0;
    uint64_t epoch=0;
    std::map<uint64_t,std::pair<int,int>> cache;
    explicit MissionScene(bool accept):accepted(accept){}
    bool begin(uint8_t*,size_t,int,int,int,const uint8_t*,bool enabled)override{return enabled;}
    void retire(size_t,size_t)override{} void underlay(size_t,size_t)override{}
    bool draw(const hd::Pose&,int,int,bool,const uint8_t*,bool,const hd::DrawOptions&,const hd::LightingFrame*)override{return true;}
    void begin_fog()override{} void fog(int,int,unsigned)override{} void end_fog(const uint8_t*)override{}
    void flush()override{}
    bool sync_indexed(int,int,int,int,const hd::Palette&)override{++syncs;return true;}
    void rgba_rect(int,int,int,int,uint32_t)override{}
#if NORMAL195_SHADOW_API
    bool classic_shadow_ready184(uint64_t current)override{
        if(current!=epoch){cache.clear();epoch=current;}
        return accepted;
    }
    bool classic_shadow_has184(uint64_t id,int width,int height)const override{
        auto it=cache.find(id);return it!=cache.end()&&it->second==std::make_pair(width,height);
    }
    bool classic_shadow_draw184(const hd::ClassicBitmap169& bitmap,const hd::ClassicDraw169& draw)override{
        need(accepted,"Rejected scene consumed a shadow");
        need(draw.effect==1&&draw.table_size==256,"Shadow remap contract changed");
        need(draw.table==g_ui->tileset_img.dark_pcx.data.data()+256*18,"Shadow did not use original dark row18");
        need(draw.left<draw.right&&draw.top<draw.bottom,"Empty shadow submitted");
        need(draw.left>=0&&draw.top>=0&&draw.right<=640&&draw.bottom<=480,"Shadow clipping exceeded viewport");
        if(!classic_shadow_has184(bitmap.identity,bitmap.width,bitmap.height)) {
            need(bitmap.pixels&&bitmap.width>0&&bitmap.height>0,"Missing original GRP mask");
            bool covered=false;
            for(size_t i=1;i<size_t(bitmap.width)*bitmap.height*2;i+=2)covered|=bitmap.pixels[i]!=0;
            need(covered,"Empty original shadow mask");
            cache[bitmap.identity]={bitmap.width,bitmap.height};++maskDecodes;
        } else need(!bitmap.pixels,"Warm shadow was decoded again");
        ++shadows;return true;
    }
#endif
};

static void render_restored_fog(std::vector<uint8_t>& scratch) {
    const auto before=save_game();
    // Use the actual mission palette and GRPs. No HD artwork is fabricated:
    // restored snapshots intentionally retain their null HD observation.
    g_ui->hd2_palette.prepare(g_ui->tileset_img.wpe.data());
    need(g_ui->hd2_palette.ready,"Mission palette unavailable");
    const auto originalDark=g_ui->tileset_img.dark_pcx.data;
    need(originalDark.size()>=256*19,"Mission darkness table unavailable");
    need(std::all_of(originalDark.begin(),originalDark.begin()+256,[&](uint8_t v){return v==originalDark[0];}),
         "Original mission darkness row is not uniform");
    for(int mode=0;mode<3;++mode) {
        const bool accept=mode!=0,nonuniform=mode==2;
        if(nonuniform)g_ui->tileset_img.dark_pcx.data[37]^=1;
        MissionScene scene(accept);
        for(int repeat=0;repeat<5;++repeat) {
            scene.shadows=scene.syncs=0;
            const size_t previousDecodes=scene.maskDecodes;
            std::fill(scratch.begin(),scratch.end(),60);
            {
                hd::SceneScope scope(&scene);
                g_ui->hd2_details.begin(true,scratch.data(),640,640,480,480,g_ui->tileset_img.wpe.data());
                hd::ObserveFrame writes(&g_ui->hd2_details);
                g_ui->draw_sprites(scratch.data(),640);
                g_ui->hd2_details.finish_gpu();
            }
            const bool accelerated=bool(NORMAL195_SHADOW_API)&&accept&&!nonuniform;
            need(scene.shadows==(accelerated?12u:0u),"Unexpected real mission shadow route count");
            need(scene.syncs==(accelerated?0u:12u),"Real mission shadow synchronization count changed");
            if(accelerated&&repeat)need(scene.maskDecodes==previousDecodes,"Warm mission shadows decoded again");
            std::cout << "ROUTE {\"accepted\":" << (accept?"true":"false")
                      << ",\"customNonuniformFog\":" << (nonuniform?"true":"false")
                      << ",\"frame\":" << repeat << ",\"gpuShadows\":" << scene.shadows
                      << ",\"syncRequests\":" << scene.syncs << ",\"maskDecodes\":" << scene.maskDecodes << "}\n";
        }
        g_ui->hd2_details.release();
        if(nonuniform)g_ui->tileset_img.dark_pcx.data[37]^=1;
    }
    need(g_ui->tileset_img.dark_pcx.data==originalDark,"Controlled fallback changed original darkness table");
    need(save_game()==before,"Rendering changed the mission save or simulation state");
    const auto after=sample("afterRecordedGpuFrames");
    need(after.frozen==15&&after.trusted==0&&after.shadows==15&&after.untrusted==15&&after.overlapping==12,
         "GPU routing exposed or replaced a remembered fog snapshot");
    g_ui->hd2_palette.ready=false;
}

int main(int argc, char** argv) {
    try {
        std::cout.setf(std::ios::unitbuf);
        need(argc == 6, "usage: fog-mission STARDAT BROODAT PATCH STARCRAFT OUTPUT_CHK");
        for (int i = 0; i < 4; ++i) open_archive(i, argv[i + 1]);
        openbw_init_campaign(640, 480, 104);
        need(g_campaign && g_ui->my_player == 3, "Wrong campaign or player");
        verify_retail_darkness();
        const auto* chk = openbw_campaign_chk();
        const int length = openbw_campaign_chk_len();
        need(chk && length > 0, "Original campaign CHK unavailable");
        std::ofstream output(argv[5], std::ios::binary);
        output.write(reinterpret_cast<const char*>(chk), length);
        output.close();
        need(output.good(), "Cannot save external mission inspection input");
        const auto initial=sample("initialized");
        need(initial.frozen==0&&initial.untrusted==0,"Initial mission fog changed");
        std::vector<uint8_t> scratch(640 * 480);
        auto draw_sprites = [&] {
            // Execute the actual per-render visibility and snapshot updates plus
            // sprite draw cleanup. Terrain/HUD and HD output are not benchmarked.
            std::fill(scratch.begin(), scratch.end(), 0);
            g_ui->draw_sprites(scratch.data(), 640);
        };
        // Run the original campaign. Do not accelerate its countdown, alter fog,
        // reveal units, change camera, or inject game commands.
        for (int i = 0; i < 2400 && !g_ui->outcome; ++i) { native_step(); draw_sprites(); }
        const auto revealed=sample("after2400steps");
        need(revealed.frozen==15&&revealed.trusted==15&&revealed.shadows==15&&revealed.untrusted==0,"Original opening reveal changed");
        need(g_campaign->ai_error.empty(), "Mission AI reported an error");
        auto saved = save_game();
        // Keep derived mission data beside the external CHK, never in source.
        // The runner compares complete baseline/candidate serialized state.
        std::ofstream snapshot(std::string(argv[5])+".save",std::ios::binary);
        snapshot.write(reinterpret_cast<const char*>(saved.data()),saved.size());
        snapshot.close();
        need(snapshot.good(),"Cannot save external mission state evidence");
        restore_game(saved);
        const auto restored=sample("afterSaveRestore");
        need(restored.frozen==15&&restored.trusted==0&&restored.shadows==15&&restored.untrusted==15,"Existing save snapshot semantics changed");
        // Pan to the northeast revealed Terran base without changing visibility
        // or simulation. Current screen dimensions clamp its view to the map.
        g_ui->screen_pos = xy(2432, 0);
        g_ui->clamp_viewport();
        draw_sprites();
        const auto northeast=sample("restoredNortheastCamera");
        need(northeast.overlapping==12,"Real northeast camera shadow overlap changed");
        render_restored_fog(scratch);
        std::cout << "RESULT {\"passed\":true,\"mission\":\"zerg04\",\"code\":104,\"chkBytes\":"
                  << length << ",\"outcome\":" << g_ui->outcome << ",\"shadowApi\":" << (NORMAL195_SHADOW_API?"true":"false") << "}\n";
        close_game();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
