// Native acceptance scenarios. Fixtures explicitly identify all diagnostic setup.
void ticks(commands& in,int n){for(int i=0;i<n&&!g_ui->outcome;++i)in.advance();healthy();}
template<class Predicate> void until(commands& in,Predicate predicate,int limit,const std::string& why){for(int i=0;i<limit&&!predicate()&&!g_ui->outcome;++i)in.advance();require(predicate(),why);healthy();}
void bootstrap(commands& in,int p){until(in,[&]{return dc(p,ACTIVE)&&!dc(GLOBAL,115);},100,"Bootstrap did not activate seat");ticks(in,4);}
void deal(commands& in,int p){in.click(p,Redraw);until(in,[&]{return dc(p,PREPARED)&&!dc(p,STAGE);},160,"Ordinary DEAL failed");}
void one_input(commands& in,int p,int action){
    until(in,[&]{return !dc(p,INPUT_LOCK)&&g_ui->xy_length(dealer(p)->position-tables[p])<=8;},160,"Dealer did not return home");
    auto* u=dealer(p);const auto old=g_ui->get_unit_id(u).raw_value;in.click(p,action);
    bool departed=false;
    until(in,[&]{auto*v=by_id(old);require(v,"Dealer disappeared");if(g_ui->xy_length(v->position-tables[p])>8)departed=true;return departed&&g_ui->xy_length(v->position-tables[p])<=8&&!dc(p,INPUT_LOCK);},180,"One-shot control did not return home");
}
int men(int p){int n=0;for(auto*u:ptr(g_ui->st.player_units[p]))if(!g_ui->unit_dying(u)&&!g_ui->ut_turret(u)&&(u->unit_type->group_flags&GroupFlags::Men))++n;return n;}
void controls_case(const std::string& map,unsigned mask,int p,const std::string& out){
    open(map,mask,p,false);commands in;bootstrap(in,p);in.move(p,dealer(p),tables[p]);ticks(in,4);select_dealer_view(p);capture(out+"/table-initial.ppm",tables[p]);auto initial=save_game();
    const int starting=g_ui->st.current_minerals[p];deal(in,p);require(g_ui->st.current_minerals[p]==starting,"First DEAL charged chips");
    require(dc(GLOBAL,CLOCK)<80,"Manual DEAL was actually the automatic deal");auto prepared=save_game();
    for(int i=0;i<5;++i){restore_game(prepared);commands q;auto cards=hand(p);one_input(q,p,i);ticks(q,120);
        require(held(p)==(1u<<i),"One HOLD command toggled more than once or wrong card");require(hand(p)==cards&&!dc(p,REDRAWS)&&!dc(p,COMMITTED),"HOLD path accidentally activated another pad");
        require(g_ui->xy_length(dealer(p)->position-tables[p])<=8,"Teleported Dealer retained old movement goal");
    }
    restore_game(prepared);one_input(in,p,0);auto first=hand(p);const int before=g_ui->st.current_minerals[p];one_input(in,p,Redraw);
    until(in,[&]{return dc(p,PREPARED)&&!dc(p,STAGE);},180,"First redraw failed");auto second=hand(p);
    require(second[0]==first[0]&&g_ui->st.current_minerals[p]==before-2&&dc(p,REDRAWS)==1,"First redraw lost held card or wrong cost");
    for(int i=1;i<5;++i)require(std::find(first.begin(),first.end(),second[i])==first.end(),"Discarded card reused in same round");
    ticks(in,100);require(dc(p,REDRAWS)==1&&hand(p)==second,"One REDRAW input repeated after teleport");
    capture(out+"/table-held.ppm",tables[p]);one_input(in,p,Redraw);until(in,[&]{return dc(p,PREPARED)&&!dc(p,STAGE);},180,"Second redraw failed");
    auto third=hand(p);require(g_ui->st.current_minerals[p]==before-6&&dc(p,REDRAWS)==2&&third[0]==first[0],"Second redraw wrong cost/hold");
    for(int i=1;i<5;++i)require(std::find(first.begin(),first.end(),third[i])==first.end()&&std::find(second.begin(),second.end(),third[i])==second.end(),"Deck replacement repeated previously dealt card");
    const int after=g_ui->st.current_minerals[p];one_input(in,p,Redraw);require(hand(p)==third&&dc(p,REDRAWS)==2&&g_ui->st.current_minerals[p]==after,"Third redraw was not rejected");
    restore_game(prepared);g_ui->st.current_minerals[p]=1;auto broke_hand=hand(p);one_input(in,p,Redraw);
    require(hand(p)==broke_hand&&!dc(p,REDRAWS)&&g_ui->st.current_minerals[p]==1,"Unaffordable redraw changed cards or charged chips");
    restore_game(prepared);const int old_men=men(p);one_input(in,p,Play);require(dc(p,COMMITTED)==1&&men(p)>old_men,"PLAY did not grant army");const int committed_men=men(p),chips=g_ui->st.current_minerals[p];
    ticks(in,100);require(men(p)==committed_men&&g_ui->st.current_minerals[p]==chips,"PLAY retriggered after teleport");
    // All-held rejection is a bounded input fixture: flags are reached through ordinary moves.
    restore_game(prepared);for(int i=0;i<5;++i)one_input(in,p,i);auto allheld=hand(p);const int fullchips=g_ui->st.current_minerals[p];one_input(in,p,Redraw);
    require(held(p)==31&&hand(p)==allheld&&!dc(p,REDRAWS)&&g_ui->st.current_minerals[p]==fullchips,"All-held redraw charged or changed cards");
    restore_game(prepared);one_input(in,p,Plan);one_input(in,p,Plan);capture(out+"/table-repair.ppm",tables[p]);
    std::cout<<"RESULT {\"build\":118,\"passed\":true,\"mode\":\"controls\",\"ordinaryControls\":true,\"holdPaths\":5,\"noRepeatWaitFrames\":120,\"redrawCosts\":[2,4],\"checks\":"<<checks<<"}\n";
}
void evaluate_case(const std::string& map,const std::string& out){
    open(map,1,0,false);commands in;bootstrap(in,0);
    std::vector<std::array<int,5>> cases={{{0,5,14,27,48}},{{0,1,14,27,48}},{{0,1,12,13,48}},{{0,1,2,27,48}},{{0,5,10,15,16}},{{0,8,20,32,48}},{{0,1,2,12,13}},{{0,1,2,3,48}},{{0,4,8,12,16}},{{32,36,40,44,48}},{{48,1,6,11,12}},{{48,0,4,8,12}},{{28,32,36,40,44}},{{0,5,10,15,48}}};
    auto anchors=cases;for(auto h:anchors){std::sort(h.begin(),h.end());do{cases.push_back(h);}while(std::next_permutation(h.begin(),h.end()));}
    uint32_t rng=118;for(int j=0;j<512;++j){std::array<int,5> h;std::set<int> used;for(int&i:h){do{rng=rng*1664525u+1013904223u;i=int(rng%52);}while(!used.insert(i).second);}cases.push_back(h);}
    std::set<int> categories;
    for(const auto&h:cases){
        // Diagnostic injection ONLY: five input cards and evaluator entry stage.
        // No category, multiplicity, suit, or straight result is precomputed for the map.
        g_campaign->deaths[GLOBAL][CLOCK]=20;g_campaign->deaths[0][PREPARED]=0;
        for(int i=0;i<5;++i)g_campaign->deaths[0][CARD+i]=h[i];g_campaign->deaths[0][STAGE]=20;
        until(in,[&]{return dc(0,PREPARED)&&dc(0,STAGE)==0;},12,"Map evaluator failed to complete");
        int expected=orbit_oracle118::evaluate(h).category;require(dc(0,RANK)==expected,"Map category disagrees on evaluator fixture");categories.insert(expected);
    }
    require(categories.size()==10,"Evaluator fixtures missed a poker category");
    std::cout<<"RESULT {\"build\":118,\"passed\":true,\"mode\":\"evaluate\",\"diagnosticInputCards\":true,\"fixtures\":"<<cases.size()<<",\"categories\":10,\"checks\":"<<checks<<"}\n";
}
void strategy_step(unsigned mask,commands& in,std::array<seat_bot,4>& bots,bool repair=true){
    if(in.network&&g_ui->st.current_frame%4)return;
    for(int p=0;p<4;++p)if(mask&(1u<<p))bots[p].step(p,in,repair&&dc(GLOBAL,107)<=37&&g_ui->st.current_minerals[p]>=8?2:0);
}
void evacuate_army(unsigned mask,commands& in){
    for(int p=0;p<4;++p)if(mask&(1u<<p))for(auto*u:ptr(g_ui->st.player_units[p]))
        if(!g_ui->unit_dying(u)&&!g_ui->ut_building(u)&&!g_ui->ut_turret(u)&&!g_ui->unit_is(u,UnitTypes::Terran_Civilian))in.move(p,u,xy(1472,1472));
}
void play_case(const std::string& map,unsigned mask,int local,int frames,const std::string& out,const std::string& mode){
    bool network=__builtin_popcount(mask)>1;open(map,mask,local,network);commands in;in.network=network;std::array<seat_bot,4> bots;observation seen;
    std::vector<uint64_t> hashes;std::vector<std::array<int,3>> hull;int previous=-1,natural_breach=0,repair_commits=0,previous_phase=-1,natural_leaks=0,timeout_leaks=0;bool heldshot=false;
    for(int i=0;i<frames&&!g_ui->outcome;++i){
        if(mode=="win")strategy_step(mask,in,bots);
        if(mode=="evacuate"&&g_ui->st.current_frame%48==0)evacuate_army(mask,in);
        const int old_hull=dc(GLOBAL,107),oldclock=dc(GLOBAL,CLOCK),oldphase=dc(GLOBAL,PHASE);
        in.advance();seen.update(mask);
        if(dc(GLOBAL,PHASE)<=1&&dc(GLOBAL,CLOCK)>0){const int expected=std::max(0,(dc(GLOBAL,PHASE)==0?60:90)-dc(GLOBAL,CLOCK)/8);require(std::abs(g_campaign->countdown_ms/1000-expected)<=1,"Displayed countdown diverges from map phase deadline");}
        if(oldphase==1&&dc(GLOBAL,107)<old_hull){if(oldclock>=720)timeout_leaks+=old_hull-dc(GLOBAL,107);else natural_leaks+=old_hull-dc(GLOBAL,107);}
        if(previous_phase!=dc(GLOBAL,PHASE)){
            previous_phase=dc(GLOBAL,PHASE);std::cout<<"PHASE frame="<<g_ui->st.current_frame<<" wave="<<wave()<<" phase="<<previous_phase<<" hull="<<dc(GLOBAL,107)<<" naturalLeaks="<<natural_leaks<<" timeoutLeaks="<<timeout_leaks<<" fleets=";
            for(int p=0;p<4;++p)if(mask&(1u<<p)){std::map<int,int> counts;for(auto*u:ptr(g_ui->st.player_units[p]))if(!g_ui->unit_dying(u)&&!g_ui->ut_turret(u)&&!g_ui->ut_building(u))++counts[int(u->unit_type->id)];std::cout<<'P'<<p<<'[';for(auto c:counts)std::cout<<c.first<<':'<<c.second<<',';std::cout<<"]chips="<<g_ui->st.current_minerals[p]<<' ';}std::cout<<'\n';
        }
        if(dc(GLOBAL,107)>old_hull&&old_hull)++repair_commits;
        if(oldphase==1&&dc(GLOBAL,107)<old_hull&&oldclock<680&&!natural_breach)natural_breach=g_ui->st.current_frame;
        if(previous!=wave()){previous=wave();hull.push_back({wave(),dc(GLOBAL,107),g_ui->st.current_frame});std::cout<<"WAVE "<<wave()<<" hull="<<dc(GLOBAL,107)<<" frame="<<g_ui->st.current_frame<<'\n';}
        if(!heldshot&&held(local)&&dc(local,PREPARED)&&!dc(local,STAGE)){capture(out+"/table-held.ppm",tables[local]);heldshot=true;}
        if(!network&&(g_ui->st.current_frame%32==0||g_ui->outcome))hashes.push_back(sync89());
        if(g_ui->st.current_frame%240==0)healthy();
    }
    healthy();std::cout<<"FINALSTATE hull="<<dc(GLOBAL,107)<<" men="<<men(local)<<" chips="<<g_ui->st.current_minerals[local]<<" repairCommits="<<repair_commits<<"\n";const int outcome=g_ui->outcome,endframe=g_ui->st.current_frame,endwave=wave(),endhull=dc(GLOBAL,107);const auto finalhash=sync89();
    require(outcome==(mode=="win"?1:2),mode=="win"?"Ordinary poker strategy did not achieve victory":"Unattended/evacuated defense did not lose");
    if(mode=="win")require(endwave==24&&dc(GLOBAL,PHASE)==3,"Victory did not clear all24waves");
    if(mode=="evacuate")require(natural_breach>0,"Ground enemies never breached before battle timeout");
    capture(out+"/vault-final.ppm",xy(2048,2048));
    bool replay=false;
    if(!network){auto bytes=native_replay::save();std::ofstream file(out+"/commands.rep",std::ios::binary);file.write((char*)bytes.data(),bytes.size());file.close();
        native_replay::open(bytes.data(),bytes.size());size_t sampled=0;for(int f=0;f<endframe;++f){native_step();if(g_ui->st.current_frame%32==0||f+1==endframe)require(sync89()==hashes.at(sampled++),"Recorded ordinary commands replay diverged");}require(sampled==hashes.size(),"Replay checkpoint count differs");require(sync89()==finalhash,"Replay final world differs");replay=true;}
    std::cout<<"RESULT {\"build\":118,\"passed\":true,\"mode\":"<<json89(mode)<<",\"mask\":"<<mask<<",\"local\":"<<local<<",\"frames\":"<<endframe<<",\"outcome\":"<<outcome<<",\"waves\":"<<endwave<<",\"finalHull\":"<<endhull<<",\"ordinaryCommands\":"<<in.count<<",\"hiddenGameplayInjection\":false,\"peakUnits\":"<<seen.peak_units<<",\"peakEnemies\":"<<seen.enemy_peak<<",\"naturalLeaks\":"<<natural_leaks<<",\"timeoutLeaks\":"<<timeout_leaks<<",\"replayHashIntervalFrames\":32,\"repairCommits\":"<<repair_commits<<",\"groundBreachFrame\":"<<natural_breach<<",\"replayExact\":"<<(replay?"true":"false")<<",\"finalHash\":"<<finalhash<<",\"hullTrajectory\":[";
    for(size_t i=0;i<hull.size();++i){if(i)std::cout<<',';std::cout<<'['<<hull[i][0]<<','<<hull[i][1]<<','<<hull[i][2]<<']';}std::cout<<"],\"checks\":"<<checks<<"}\n";
}
void continuation_case(const std::string& map,unsigned mask,int local,const std::string& out){
    const bool network=__builtin_popcount(mask)>1;open(map,mask,local,network);commands in;in.network=network;std::array<seat_bot,4> bots;
    for(int stage=0;stage<2;++stage){
        int limit=4000;while(limit-->0&&!g_ui->outcome){strategy_step(mask,in,bots);in.advance();if(stage==0?dc(local,STAGE)>0:dc(GLOBAL,PHASE)==1&&dc(GLOBAL,CLOCK)>100)break;}
        require(limit>0,"Never reached requested midhand/midwave checkpoint");
        if(network)while(g_ui->st.current_frame%4)in.advance();auto snapshot=network?net_save():save_game();const auto before=world_bytes89();auto oldinput=in;auto oldbots=bots;
        const int f=g_ui->st.current_frame;for(int i=0;i<400;++i){strategy_step(mask,in,bots);in.advance();}auto expected=world_bytes89();
        if(network)net_restore(snapshot);else restore_game(snapshot);compare_world89(before,"Orbit checkpoint immediate world mismatch");in=oldinput;bots=oldbots;
        for(int i=0;i<400;++i){strategy_step(mask,in,bots);in.advance();}compare_world89(expected,"Orbit save continuation changed commands/RNG/combat");
        std::cout<<"CHECKPOINT kind="<<(stage?"wave":"hand")<<" frame="<<f<<" bytes="<<snapshot.size()<<" exactContinuationFrames=400\n";
    }
    healthy();std::cout<<"RESULT {\"build\":118,\"passed\":true,\"mode\":\"continuation\",\"mask\":"<<mask<<",\"network\":"<<(network?"true":"false")<<",\"checkpoints\":2,\"pairedFramesEach\":400}\n";
}
void parity_case(const std::string& map,unsigned mask,int frames){
    std::vector<uint64_t> expected;const int first=__builtin_ctz(mask);int viewpoints=0;
    for(int local=0;local<4;++local)if(mask&(1u<<local)){
        open(map,mask,local,true);commands in;in.network=true;std::array<seat_bot,4> bots;std::vector<uint64_t> actual;
        for(int f=0;f<frames&&!g_ui->outcome;++f){strategy_step(mask,in,bots);in.advance();actual.push_back(sync89());}
        healthy();if(local==first)expected=actual;else require(actual==expected,"Identical cooperative commands diverged by local viewpoint");++viewpoints;
    }
    std::cout<<"RESULT {\"build\":118,\"passed\":true,\"mode\":\"parity\",\"mask\":"<<mask<<",\"viewpoints\":"<<viewpoints<<",\"frames\":"<<expected.size()<<"}\n";
}
