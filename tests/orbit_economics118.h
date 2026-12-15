// Bounded diagnostic fixtures use the real map evaluation/commit/settlement triggers.
// Setup is deliberately separate from all full-playthrough scenarios.
void fixture_hand(commands& in,int p){
    const std::array<int,5> cards={0,1,14,27,48};
    for(int i=0;i<5;++i)g_campaign->deaths[p][CARD+i]=cards[i];
    g_campaign->deaths[p][PREPARED]=0;g_campaign->deaths[p][STAGE]=20;
    until(in,[&]{return dc(p,PREPARED)&&!dc(p,STAGE);},12,"Economic fixture evaluator did not finish");
    require(dc(p,RANK)==1,"Economic fixture must evaluate as pair");
}
void economics_case(const std::string& map){
    open(map,1,0,false);commands in;bootstrap(in,0);fixture_hand(in,0);auto base=save_game();int scenarios=0;
    for(auto spec:std::vector<std::array<int,3>>{{37,12,3},{39,12,1},{40,12,0},{37,7,0},{37,8,3}}){
        restore_game(base);in=commands{};g_campaign->deaths[GLOBAL][107]=spec[0];g_ui->st.current_minerals[0]=spec[1];
        one_input(in,0,Plan);one_input(in,0,Plan);require(dc(0,PLAN)==2,"PLAN failed to cycle to REPAIR");one_input(in,0,Play);ticks(in,4);
        require(dc(GLOBAL,107)==spec[0]+spec[2],"Repair hull result/cap wrong");
        require(g_ui->st.current_minerals[0]==spec[1]-(spec[2]?8:0),"Repair cost or full-hull refund wrong");++scenarios;
    }
    for(int premen:{59,60,61,64}){
        restore_game(base);in=commands{};int n=men(0);for(int j=n;j<premen;++j){auto*u=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Marine),xy(1600+(j%10)*24,1600+(j/10)*24),0);require(u,"Cannot prepare bounded fleet fixture");}
        require(men(0)==premen&&g_ui->trigger_command_count(0,0,230,false)==premen,"Fleet boundary setup inaccurate");const int chips=g_ui->st.current_minerals[0];one_input(in,0,Play);
        require(men(0)==premen+(premen<61?5:0),"Fleet threshold granted wrong army");require(g_ui->st.current_minerals[0]==chips+(premen>=61?15:0),"Crossing fleet threshold granted both troops and bank chips");++scenarios;
    }
    for(int premen:{64,65}){
        restore_game(base);in=commands{};for(int j=men(0);j<premen;++j)require(g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Marine),xy(1600+(j%10)*24,1600+(j/10)*24),0),"Cannot prepare full-fleet fold fixture");
        const int chips=g_ui->st.current_minerals[0];g_campaign->deaths[GLOBAL][CLOCK]=480;ticks(in,2);
        require(dc(0,COMMITTED)==2&&men(0)==premen+(premen==64?1:0),"Deadline fold exceeded64combat troops");require(g_ui->st.current_minerals[0]==chips+(premen==65?3:0),"Full-fleet fold banked twice or wrong reward");++scenarios;
    }
    {
        restore_game(base);in=commands{};auto* mechanical=find89(UnitTypes::Terran_Goliath,0);auto* medic=find89(UnitTypes::Terran_Medic,0);
        auto* archon=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Protoss_Archon),xy(1760,1952),0);require(mechanical&&medic&&archon,"Missing refit fixture units");
        mechanical->hp=fp8::integer(1);medic->energy=fp8::integer(1);archon->shield_points=fp8::integer(1);
        in.move(0,mechanical,xy(1536,1792));ticks(in,4);const auto prior_order=mechanical->order_type->id;const auto prior_target=mechanical->order_target.pos;
        auto* casualty=find89(UnitTypes::Terran_Marine,0);const auto casualty_id=g_ui->get_unit_id(casualty).raw_value;g_ui->kill_unit(casualty);
        g_campaign->deaths[GLOBAL][107]=17;g_campaign->deaths[GLOBAL][PHASE]=2;g_campaign->deaths[GLOBAL][CLOCK]=1;ticks(in,2);
        require(mechanical->hp==mechanical->unit_type->hitpoints&&archon->shield_points==fp8::integer(archon->unit_type->shield_points)&&medic->energy==g_ui->unit_max_energy(medic),"Survivor refit did not restore actualHP/shields/energy");
        require(dc(GLOBAL,107)==17&&!by_id(casualty_id),"Refit repaired Hull or resurrected destroyed troops");require(mechanical->order_type->id==prior_order&&mechanical->order_target.pos==prior_target,"Refit replaced an ordinary player movement order");++scenarios;
    }
    for(int raisers:{1,2,3,4}){
        open(map,15,0,true);commands net;net.network=true;bootstrap(net,0);for(int p=0;p<4;++p)fixture_hand(net,p);
        for(int p=0;p<raisers;++p)one_input(net,p,Plan);
        for(int p=0;p<4;++p)one_input(net,p,Play);
        until(net,[&]{return dc(GLOBAL,PHASE)==1&&dc(GLOBAL,112);},220,"Cooperative wager did not begin battle");
        const bool challenge=raisers>2;require(dc(GLOBAL,109)==int(challenge),"RAISE ignored strict majority/tie rule");
        for(int p=0;p<4;++p)require(g_ui->st.current_minerals[p]==12-(challenge&&p<raisers?4:0),"RAISE payment/refund differs across owners");
        while(g_ui->st.current_frame%4)net.advance();auto battle=net_save();
        for(int leaks:{0,1}){
            net_restore(battle);net=commands{};net.network=true;
            // Diagnostic settlement only: verifies both payout branches and once-only behavior.
            g_campaign->deaths[GLOBAL][PHASE]=2;g_campaign->deaths[GLOBAL][CLOCK]=1;g_campaign->deaths[GLOBAL][108]=leaks;
            std::array<int,4> before;for(int p=0;p<4;++p)before[p]=g_ui->st.current_minerals[p];ticks(net,4);
            for(int p=0;p<4;++p){const int expected=7+(challenge&&!leaks?2+(p<raisers?10:0):0);require(g_ui->st.current_minerals[p]==before[p]+expected,"Challenge clean/leaked payout incorrect or duplicated");}
        }++scenarios;
    }
    healthy();std::cout<<"RESULT {\"build\":118,\"passed\":true,\"mode\":\"economics\",\"diagnosticSetup\":true,\"scenarios\":"<<scenarios<<",\"fleetMenBoundaries\":[59,60,61,64],\"raiseVotesFourPlayers\":[1,2,3,4],\"checks\":"<<checks<<"}\n";
}
void leave_case(const std::string& map){
    open(map,9,3,true);commands net;net.network=true;bootstrap(net,3);require(dc(GLOBAL,ACTIVE_COUNT)==2,"Sparse roster incorrectly counted");
    auto* tank=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Siege_Tank_Siege_Mode),xy(1856,1856),0);require(tank,"Cannot create bounded siege rescue fixture");const auto tankid=g_ui->get_unit_id(tank).raw_value;
    net.leave(0);ticks(net,40);require(!dc(0,ACTIVE)&&dc(3,ACTIVE)&&dc(GLOBAL,ACTIVE_COUNT)==1,"Real leave did not update sparse census");require(!dealer(0)&&dealer(3),"Real leave removed wrong Dealer");
    auto* rescued=by_id(tankid);require(rescued&&rescued->owner==7,"Sieged army was not rescued to shared bank owner");
    std::array<seat_bot,4> bots;for(int f=0;f<1800&&!g_ui->outcome;++f){strategy_step(8,net,bots);net.advance();}
    require(wave()>=2,"Non-P1 survivor could not advance after host leave");healthy();
    std::cout<<"RESULT {\"build\":118,\"passed\":true,\"mode\":\"leave\",\"initialMask\":9,\"survivorMask\":8,\"actualLeaveCommand\":true,\"diagnosticSiegedUnitOnly\":true,\"waves\":"<<wave()<<"}\n";
}
void effects_case(const std::string& map){
    open(map,1,0,false);commands in;bootstrap(in,0);fixture_hand(in,0);one_input(in,0,Play);until(in,[&]{return dc(GLOBAL,PHASE)==1;},240,"No battle for EUD effect fixture");
    auto* marine=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Marine),xy(768,800),0);
    auto* target=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Zerg_Zergling),xy(848,800),6);require(marine&&target,"Cannot create bounded combat fixture");
    const int initialhp=target->hp.raw_value;const auto tid=g_ui->get_unit_id(target).raw_value,mid=g_ui->get_unit_id(marine).raw_value;
    g_ui->cmds.select(&mid,1);g_ui->cmds.order(Orders::AttackUnit,target->position,tid,false);
    until(in,[&]{return target->hp.raw_value<initialhp;},100,"Map EUD weapon never caused actual damage");
    const int damage=(initialhp-target->hp.raw_value)/256;require(damage==12,"Map-authored Marine weapon damage did not reach combat");
    g_ui->kill_unit(target);ticks(in,30);marine=by_id(mid);require(marine,"Combat witness marine died");marine->hp=fp8::integer(50);
    auto* medic=g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Medic),xy(720,800),0);require(medic,"Cannot create bounded medic fixture");const auto medicid=g_ui->get_unit_id(medic).raw_value;
    g_ui->cmds.select(&medicid,1);g_ui->cmds.order(Orders::MedicHeal,marine->position,mid,false);
    until(in,[&]{return marine->hp.integer_part()>50;},100,"Reward Medic cannot actually heal");
    require(g_ui->get_unit_type(UnitTypes::Zerg_Zergling)->hitpoints.integer_part()==83,"Wave1 HP EUD write not reflected in unit type");healthy();
    std::cout<<"RESULT {\"build\":118,\"passed\":true,\"mode\":\"effects\",\"diagnosticCombatTargets\":true,\"realWeaponDamage\":"<<damage<<",\"realMedicHealing\":true,\"waveOneLingHP\":83}\n";
}
void admission_case(const std::string& map){
    open(map,1,0,false);commands in;bootstrap(in,0);auto chk=read_asset(3,"staredit/scenario.chk");require(stardroid_map116::classify(chk.data(),chk.size())==stardroid_map116::brood_war,"Actual delivered map is not classified Brood War required");
    require(g_ui->game_st.eud_enabled95,"Actual map was not detected as EUD");const auto before=world_bytes89();auto* ui=g_ui;
    for(bool network:{false,true}){int races[]={1,1,1,1,1,1,0,1},controllers[]={1,0,0,0,0,0,2,2};bool rejected=false;
        try{configured_init(1040,480,0,races,controllers,1,false,false,network,nullptr,false,false,true,nullptr,nullptr,0,2,24,0);}catch(const std::exception&e){rejected=std::string(e.what()).find("requires Brood War")!=std::string::npos;}
        require(rejected&&g_ui==ui,"Classic admission did not reject without replacing live game");compare_world89(before,"Rejected Classic launch changed current game");
    }
    std::cout<<"RESULT {\"build\":118,\"passed\":true,\"mode\":\"admission\",\"actualMapEUD\":true,\"broodWarRequired\":true,\"classicRejectContexts\":2,\"worldPreserved\":true}\n";
}
void isolation_case(const std::string& map){
    open(map,15,0,true);commands in;in.network=true;bootstrap(in,0);for(int p=0;p<4;++p)in.click(p,Redraw);
    until(in,[&]{for(int p=0;p<4;++p)if(!dc(p,PREPARED)||dc(p,STAGE))return false;return true;},180,"Simultaneous four-player DEAL failed");
    std::array<std::array<int,5>,4> cards;for(int p=0;p<4;++p)cards[p]=hand(p);
    one_input(in,2,3);ticks(in,80);
    for(int p=0;p<4;++p){require(hand(p)==cards[p],"One player HOLD changed another hand");require(held(p)==(p==2?8u:0u),"HOLD leaked across player counters");require(g_ui->st.current_minerals[p]==12,"HOLD spent another player's chips");}
    one_input(in,2,Redraw);until(in,[&]{return dc(2,PREPARED)&&!dc(2,STAGE);},180,"Player3 redraw did not finish");
    for(int p=0;p<4;++p)if(p!=2)require(hand(p)==cards[p]&&!dc(p,REDRAWS)&&g_ui->st.current_minerals[p]==12,"Paid redraw changed another player's cards/chips");
    require(hand(2)[3]==cards[2][3]&&dc(2,REDRAWS)==1&&g_ui->st.current_minerals[2]==10,"Owner redraw wrong cost/heldslot");
    std::cout<<"RESULT {\"build\":118,\"passed\":true,\"mode\":\"isolation\",\"players\":4,\"ordinaryCommandsOnly\":true}\n";
}
void rewards_case(const std::string& map){
    const std::array<std::array<int,5>,10> hands={{{0,5,14,27,48},{0,1,14,27,48},{0,1,12,13,50},{0,1,2,27,48},{0,5,10,15,16},{0,8,20,32,48},{0,1,2,12,13},{0,1,2,3,48},{0,4,8,12,16},{32,36,40,44,48}}};
    // Independent advertised class/type expectation. Exact quantity is taken from
    // observed reward deltas below; no category or reward counter is injected.
    const std::vector<std::set<int>> classes={{0},{0,32},{3},{38},{66},{68,34},{5,3},{20},{78,34},{28,76,34}};
    open(map,1,0,false);commands in;bootstrap(in,0);auto initial=save_game();
    for(int rank=0;rank<10;++rank){restore_game(initial);in=commands{};for(int i=0;i<5;++i)g_campaign->deaths[0][CARD+i]=hands[rank][i];g_campaign->deaths[0][PREPARED]=0;g_campaign->deaths[0][STAGE]=20;
        until(in,[&]{return dc(0,PREPARED)&&!dc(0,STAGE);},12,"Reward fixture evaluator failed");require(dc(0,RANK)==rank&&orbit_oracle118::evaluate(hands[rank]).category==rank,"Reward fixture rank incorrect");
        std::map<int,int> before,after;for(auto*u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&!g_ui->ut_turret(u))++before[int(u->unit_type->id)];one_input(in,0,Play);
        for(auto*u:ptr(g_ui->st.player_units[0]))if(!g_ui->unit_dying(u)&&!g_ui->ut_turret(u))++after[int(u->unit_type->id)];std::set<int> granted;
        std::cout<<"REWARD rank="<<rank<<" units=";for(auto c:after)if(c.second>before[c.first]){granted.insert(c.first);std::cout<<c.first<<':'<<c.second-before[c.first]<<',';}
        std::cout<<'\n';require(granted==classes[rank],"PLAY granted wrong unit class for evaluated rank/suit");require(dc(0,COMMITTED)==1,"PLAY did not commit reward fixture");
    }
    std::cout<<"RESULT {\"build\":118,\"passed\":true,\"mode\":\"rewards\",\"diagnosticInputCards\":true,\"normalPlayCommands\":10,\"categories\":10,\"heroAndSuitRewards\":true}\n";
}
