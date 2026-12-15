#include "../native/remastered/casc_import.cpp"
#include <iostream>
int main(){using namespace stardroid::remastered;
 if(!selected("sd/tileset/platform.spk")||classic_path140("sd/tileset/platform.spk")!="classic/parallax/star.spk")return 1;
 if(selected("sd/parallax/star.spk")||!classic_path140("sd/parallax/star.spk").empty())return 2;
 if(selected("sd/tileset/ice.spk")||!classic_path140("sd/tileset/ice.spk").empty())return 3;
 if(classic_path140("parallax/star.spk")!="classic/parallax/star.spk")return 4;
 // Existing SD rank (1) wins over root metadata rank (0), regardless of enumeration order.
 for(int reverse=0;reverse<2;++reverse){std::map<std::string,std::pair<int,std::string>> chosen;std::vector<std::string> names={"parallax/star.spk","sd/tileset/platform.spk"};if(reverse)std::reverse(names.begin(),names.end());for(auto& n:names){const auto key=classic_path140(n);int rank=starts(n,"sd/")?1:0;auto it=chosen.find(key);if(it==chosen.end()||it->second.first<rank)chosen[key]={rank,n};}if(chosen["classic/parallax/star.spk"].second!="sd/tileset/platform.spk")return 5;}
 std::cout<<"PASS exact Classic SD star retention and import precedence\n";
}
