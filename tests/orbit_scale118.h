void scale_case(const std::string& map){
    int scenarios=0;
    for(unsigned mask:{1u,3u,7u,15u}){
        const int players=__builtin_popcount(mask),local=players-1;open(map,mask,local,players>1);commands in;in.network=players>1;bootstrap(in,local);
        for(int p=0;p<players;++p)fixture_hand(in,p);
        for(int p=0;p<players;++p)one_input(in,p,Play);
        until(in,[&]{return dc(GLOBAL,PHASE)==1&&dc(GLOBAL,112);},240,"Scaling fixture never started wave");
        const int percent=players<=2?100:players==3?80:65,expected=83*percent/100;
        require(g_ui->get_unit_type(UnitTypes::Zerg_Zergling)->hitpoints.integer_part()==expected,"Cooperative HP scale not applied to DAT");
        require(count89(UnitTypes::Zerg_Zergling,6)==6*players,"Wave body count does not match actual roster");
        for(auto*u:ptr(g_ui->st.player_units[6]))if(g_ui->unit_is(u,UnitTypes::Zerg_Zergling))require(u->hp.integer_part()==expected,"Actual enemy spawned with unscaled HP");
        if(players==4){
            auto* first=find89(UnitTypes::Zerg_Zergling,6);const auto id=g_ui->get_unit_id(first).raw_value;const auto hp=first->hp;
            in.leave(0);ticks(in,8);require(dc(GLOBAL,ACTIVE_COUNT)==3,"Midwave leave did not change roster");require(by_id(id)&&by_id(id)->hp==hp,"Leaving player rescaled living enemies midwave");
            std::array<seat_bot,4> bots;int guard=3000;while(guard-->0&&!g_ui->outcome){strategy_step(14,in,bots);in.advance();if(wave()==2&&dc(GLOBAL,PHASE)==1&&dc(GLOBAL,112))break;}
            require(guard>0,"Survivors failed to start next wave after leave");const int next=(83+8)*80/100;
            require(g_ui->get_unit_type(UnitTypes::Zerg_Zergling)->hitpoints.integer_part()==next,"Next-wave HP scale ignored departed seat");
        }
        ++scenarios;
    }
    healthy();std::cout<<"RESULT {\"build\":118,\"passed\":true,\"mode\":\"scale\",\"diagnosticHandInputs\":true,\"realPlayAndLeaveCommands\":true,\"rosters\":4,\"waveOneActualHP\":[83,83,66,53],\"midwaveHPUnchanged\":true,\"nextWaveAfterLeaveHP\":72}\n";
}
