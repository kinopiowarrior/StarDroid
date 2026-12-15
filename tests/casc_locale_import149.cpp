#include "../native/remastered/casc_import.cpp"
#include <iostream>
int main(int argc, char** argv) {
    using namespace stardroid::remastered;
    if (argc == 3 && std::string(argv[1]) == "--preferences") {
        auto p = installed_locales149(argv[2]);
        std::cout << p.text << '\t' << p.audio << '\t' << json_array149(p.texts) << '\t' << json_array149(p.audios) << '\n'; return 0;
    }
    if (argc == 3 && std::string(argv[1]) == "--evidence") {
        std::map<std::string, LocaleEvidence149> evidence;
        std::ifstream input(argv[2]); std::string name;
        while (std::getline(input, name)) evidence149(evidence, lower_path(name));
        for (const auto& x : evidence) std::cout << x.first << '\t' << x.second.labels << '\t' << x.second.text << '\t' << x.second.audio << '\t' << x.second.campaign << '\t' << x.second.speech << '\n';
        return 0;
    }
    if (argc != 3) return 2;
    auto r = import_installation(argv[1], argv[2]);
    std::cout << "success=" << r.success << " files=" << r.files << " sprites=" << r.sprite_files << " bytes=" << r.bytes << " error=" << r.error << '\n';
    return r.success ? 0 : 1;
}
