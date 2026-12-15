static int faces236(int argc,char**argv){
std::string p=argv[1];
open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
setup();
{
auto& g=*g_campaign;
for(auto n:{"units","weapons","orders","sprites","images","techdata","upgrades"}) {
    a_vector<uint8_t> data;
    g.load_data_file(data,format("arr/%s.dat",n));
    auto f=fopen((std::string(argv[2])+"/"+n+".dat").c_str(),"wb");
    if(!f || fwrite(data.data(),1,data.size(),f)!=data.size() || fclose(f))return 1;
}
for(auto fn:{"arr/portdata.dat","arr/portdata.tbl","arr/mapdata.dat","arr/mapdata.tbl"})try{
 a_vector<uint8_t> data;g.load_data_file(data,fn);
 auto f=fopen((std::string(argv[2])+"/"+(fn+4)).c_str(),"wb");fwrite(data.data(),1,data.size(),f);fclose(f);
}catch(...){}
}
for(auto& mission:web_campaigns)if(mission.code==206||mission.code==207||mission.code==208||mission.code==209||mission.code==210||mission.code==301||mission.code==501){
 close_game();open_archive(3,p+(mission.expansion?"/BroodWar.mpq":"/StarCraft.mpq"));
 openbw_init_campaign(640,480,mission.code);auto& g=*g_campaign;
 for(int i=0;i<228;i++){
    int sel=g.selection_portrait144(i),script=g.scripted_portrait223(i),raw=g.unit_portrait(U(i));
    if(sel==raw&&script==raw && !(mission.code>=207 && mission.code<=210 && raw==60))continue;
    int map=0,own=0;
    for(int j=0;j<12;j++)for(auto* u:ptr(g.st.player_units[j]))if(u->unit_type->id==U(i)){
        ++map;if(j==mission.player)++own;
    }
    printf("a %d %d %d %d %d %d %d\n",mission.code,i,raw,sel,script,map,own);
 }
 fflush(stdout);
}
return 0;
}
