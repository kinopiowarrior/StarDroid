// Use a CASC API fixture with distinct text/voice bytes, exercised through
// the production importer. No translated game files are distributed.
#define main historical_casc_fixture
#include "casc_conflicts169.cpp"
#undef main

int main(int argc, char** argv) {
    try {
        check(argc == 2, "Specify a disposable directory");
        const fs::path work(argv[1]);
        const char* tags[] = {"enus","ruru","dede","eses","esmx","frfr","itit","plpl","ptbr","jajp","kokr","zhcn","zhtw"};
        const std::string mission = "campaign/terran/terran02/staredit/";
        for (size_t i = 0; i < std::size(tags); ++i) {
            const std::string text = tags[i], voice = tags[(i+1)%std::size(tags)];
            const std::string text_root = "locales/"+text+"/assets/", voice_root = "locales/"+voice+"/assets/";
            assets = base();
            assets.insert(assets.end(), {
                {"sd/"+mission+"scenario.chk","default-text"},
                {"sd/"+mission+"wav/first.wav","default-voice"},
                {text_root+mission+"scenario.chk","selected-text"},
                {voice_root+mission+"scenario.chk","speech-locale-text"},
                {text_root+mission+"wav/first.wav","text-locale-voice"},
                {voice_root+"hd2/"+mission+"wav/first.ogg","preferred-hd-voice"},
                {voice_root+mission+"wav/first.ogg","preferred-root-voice"},
                {voice_root+"sd/"+mission+"wav/first.ogg","preferred-sd-voice"},
                {voice_root+"hd2/sound/terran/marine/tmawht00.ogg","hd-only-voice"},
                {voice_root+"sd/sound/terran/marine/tmawht00.wav","unavailable",false}
            });
            if (i%2) std::reverse(assets.begin(),assets.end());
            const auto input=work/("input-"+text), output=work/("out-"+text);
            fs::create_directories(input);
            std::ofstream(input/".build.info") << "Active!DEC:1|Tags!STRING:0\n1|" << text << " text " << voice << " speech\n";
            const auto result=stardroid::remastered::import_installation(input.string(),output.string(),{});
            check(result.success,result.error);
            check(read(output/("classic/"+mission+"scenario.chk"))=="selected-text","Wrong Classic scenario translation");
            check(read(output/("classic/"+mission+"wav/first.wav"))=="preferred-sd-voice","Wrong converted speech");
            check(read(output/"classic/sound/terran/marine/tmawht00.wav")=="hd-only-voice","Skipped HD2-only voice");
            check(read(output/(voice_root+mission+"wav/first.ogg"))=="preferred-root-voice","Lost original switchable speech pack");
        }
        std::cout << "PASS 13 independent active-text/speech installation pairs and stock campaign conversion\n";
    } catch (const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
