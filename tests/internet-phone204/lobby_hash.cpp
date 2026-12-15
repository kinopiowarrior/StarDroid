// Native test host. Pipe commands run the same multiplayer engine used by the Android activity.
#include "../../native/runtime.cpp"
#include <iostream>
#include <sstream>
int main(int argc,char** argv){
    try{
        if(argc!=5)throw std::runtime_error("Expected CORE MAP SLOT DIFFICULTY");
        std::string core=argv[1];
        open_archive(0,core+"/StarDat.mpq");open_archive(1,core+"/BrooDat.mpq");
        open_archive(2,core+"/patch_rt.mpq");open_archive(3,argv[2]);
        int arrays[4][8]{};
        for(auto& row:arrays)for(int& value:row)if(!(std::cin>>value))throw std::runtime_error("Missing slot setup");
        std::cin.ignore(1000,'\n');
        std::array<std::string,8> names;
        for(std::string& n:names){
            std::string digits;std::getline(std::cin,digits);
            if(digits.size()>48||digits.size()%2)throw std::runtime_error("Encoding");
            for(size_t j=0;j<digits.size();j+=2)n.push_back(char(std::stoul(digits.substr(j,2),nullptr,16)));
        }
        configured_init(640,480,std::stoi(argv[3]),arrays[0],arrays[1],std::stoi(argv[4]),
            true,false,true,arrays[2],false,false,false,arrays[3],&names,0,0,24,0,0,false);
        std::cout<<"LOBBY_HASH "<<(uint64_t)net_assets()<<" "<<(uint64_t)net_hash()<<std::endl;
        for(std::string command;std::getline(std::cin,command);){
            std::istringstream row(command);std::string op;row>>op;
            std::ostringstream reply;
            if(op=="hash")reply<<uint64_t(net_hash());
            else if(op=="step"){net_step();reply<<g_ui->st.current_frame;}
            else if(op=="apply"){
                std::array<std::vector<uint8_t>,8> commands;
                for(auto& bytes:commands){
                    std::string hex;if(!(row>>hex))throw std::runtime_error("Missing commands");
                    if(hex=="-")continue;
                    if(hex.size()>131072||hex.size()%2)throw std::runtime_error("Invalid commands");
                    for(size_t i=0;i<hex.size();i+=2)bytes.push_back(uint8_t(std::stoul(hex.substr(i,2),nullptr,16)));
                }
                net_apply_all(commands);reply<<"ok";
            }else if(op=="collect"){
                collect_eud_camera95();
                const auto& bytes=g_ui->outgoing;
                net_validate(bytes.data(),bytes.size());
                static const char digits[]="0123456789abcdef";
                for(uint8_t b:bytes)reply<<digits[b>>4]<<digits[b&15];
                g_ui->outgoing.clear();
            }else if(op=="close")break;
            else throw std::runtime_error("Unknown test command");
            std::cout<<"RESULT "<<reply.str()<<std::endl;
        }
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}
}
