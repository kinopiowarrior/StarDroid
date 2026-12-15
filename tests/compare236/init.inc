std::string p=argv[1];
open_archive(0,p+"/StarDat.mpq");open_archive(1,p+"/BrooDat.mpq");open_archive(2,p+"/patch_rt.mpq");
setup(); auto& g=*g_campaign;
g.st.alliances[0][1]=0;g.st.alliances[1][0]=0;
