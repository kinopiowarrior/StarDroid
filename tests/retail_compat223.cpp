// Build against the previous release to write the compatibility inputs, then
// build against this release and read the same save, replay and simulation checksum.
#define main integration89_main
#include <native_ums_integration89.cpp>
#undef main
static void start_game222() {
    const int races[8]{1, 2}, controllers[8]{1, 2};
    open_archive(3, "app/src/main/assets/native/weave.scx");
    configured_init(640, 480, 0, races, controllers, 1, true, false, false, nullptr, false, false);
}
static std::vector<uint8_t> read222(const std::string& path) {
    std::ifstream stream(path, std::ios::binary);
    need89(stream.good(), "Missing previous-release fixture");
    return {std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
}
static void advance_live223(int end) {
    while (g_ui->st.current_frame < end) {
        int frame = g_ui->st.current_frame;
        if (frame == 310 || frame == 460) {
            unit_t* mover = nullptr;
            for (auto* u : ptr(g_ui->st.player_units[g_ui->my_player])) {
                if (!g_ui->unit_dying(u) && g_ui->ut_worker(u)) { mover = u; break; }
            }
            need89(mover != nullptr, "No worker for continuation input");
            uint32_t id = g_ui->get_unit_id(mover).raw_value;
            g_ui->cmds.select(&id, 1);
            const xy offset = frame == 310 ? xy(96, 64) : xy(-96, -64);
            g_ui->cmds.order(Orders::Move, mover->position + offset, 0, false);
        }
        native_step();
        need89(g_ui->st.current_frame == frame + 1, "Continuation did not advance");
    }
}

static void write_continuation223(const std::string& dir) {
    const unsigned origin = native_replay::ENGINE;
    need89(origin >= 221 && origin <= 249, "Write the reference using its original build");
    auto write = [&](const char* name, const std::vector<uint8_t>& bytes) {
        std::ofstream out(dir + name, std::ios::binary);
        out.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
        need89(out.good() && !bytes.empty(), "Could not write continuation fixture");
    };
    advance_live223(300);
    write("live.sav", save_game());
    const unsigned first = sim_checksum(g_ui->st);
    advance_live223(450);
    const unsigned middle = sim_checksum(g_ui->st);
    advance_live223(600);
    const unsigned end = sim_checksum(g_ui->st);
    write("full.rep", native_replay::save());
    std::ofstream hashes(dir + "reference.txt");
    hashes << origin << ' ' << first << ' ' << middle << ' ' << end << '\n';
    need89(hashes.good(), "Could not write reference checksums");
}

#ifdef EXPECT_RULES223
static void read_continuation223(const std::string& dir) {
    unsigned origin, first, middle, end;
    std::ifstream hashes(dir + "reference.txt");
    need89(bool(hashes >> origin >> first >> middle >> end) && (origin >= 221 && origin <= 249),
           "Invalid continuation reference");
    auto rules = [&]() {
        need89(g_ui->game_st.retail_parity223 == (origin >= 223) && g_ui->game_st.retail_parity222 == (origin >= 222),
               "Loading or seeking changed the recorded simulation rules");
    };
    auto restored = [&](int frame, unsigned checksum) {
        rules();
#ifdef EXPECT_RULES225
        need89(g_ui->game_st.retail_parity225 == (origin >= 225), "Continuation switched build 225 rules");
#endif
#ifdef EXPECT_RULES226
        need89(g_ui->game_st.retail_parity226 == (origin >= 226), "Continuation switched build 226 rules");
#endif
#ifdef EXPECT_RULES227
        need89(g_ui->game_st.retail_parity227 == (origin >= 227), "Continuation switched build 227 rules");
#endif
#ifdef EXPECT_RULES228
        need89(g_ui->game_st.retail_parity228 == (origin >= 228), "Continuation switched build 228 rules");
#endif
#ifdef EXPECT_RULES229
        need89(g_ui->game_st.retail_parity229 == (origin >= 229), "Continuation switched build 229 rules");
#endif
#ifdef EXPECT_RULES230
        need89(g_ui->game_st.retail_parity230 == (origin >= 230), "Continuation switched build 230 rules");
#endif
#ifdef EXPECT_RULES231
        need89(g_ui->game_st.retail_parity231 == (origin >= 231), "Continuation switched build 231 rules");
#endif
#ifdef EXPECT_RULES232
        need89(g_ui->game_st.retail_parity232 == (origin >= 232), "Continuation switched build 232 rules");
#endif
#ifdef EXPECT_RULES233
        need89(g_ui->game_st.retail_parity233 == (origin >= 233), "Continuation switched build 233 rules");
#endif
#ifdef EXPECT_RULES234
        need89(g_ui->game_st.retail_parity234 == (origin >= 234), "Continuation switched build 234 rules");
#endif
#ifdef EXPECT_RULES235
        need89(g_ui->game_st.retail_parity235 == (origin >= 235), "Continuation switched build 235 rules");
#endif
#ifdef EXPECT_RULES236
        need89(g_ui->game_st.retail_parity236 == (origin >= 236), "Continuation switched build 236 rules");
#endif
#ifdef EXPECT_RULES237
        need89(g_ui->game_st.retail_parity237 == (origin >= 237), "Continuation switched build 237 rules");
#endif
#ifdef EXPECT_RULES238
        need89(g_ui->game_st.retail_parity238 == (origin >= 238), "Continuation switched build 238 rules");
#endif
#ifdef EXPECT_RULES239
        need89(g_ui->game_st.retail_parity239 == (origin >= 239), "Continuation switched build 239 rules");
#endif
#ifdef EXPECT_RULES240
        need89(g_ui->game_st.retail_parity240 == (origin >= 240), "Continuation switched build 240 rules");
#endif
#ifdef EXPECT_RULES241
        need89(g_ui->game_st.retail_parity241 == (origin >= 241), "Continuation switched build 241 rules");
#endif
#ifdef EXPECT_RULES242
        need89(g_ui->game_st.retail_parity242 == (origin >= 242), "Continuation switched build 242 rules");
#endif
#ifdef EXPECT_RULES243
        need89(g_ui->game_st.retail_parity243 == (origin >= 243), "Continuation switched build 243 rules");
#endif
#ifdef EXPECT_RULES244
        need89(g_ui->game_st.retail_parity244 == (origin >= 244), "Continuation switched build 244 rules");
#endif
#ifdef EXPECT_RULES245
        need89(g_ui->game_st.retail_parity245 == (origin >= 245), "Continuation switched build 245 rules");
#endif
#ifdef EXPECT_RULES246
        need89(g_ui->game_st.retail_parity246 == (origin >= 246), "Continuation switched build 246 rules");
#endif
#ifdef EXPECT_RULES249
        need89(g_ui->game_st.retail_parity249 == (origin >= 249), "Continuation switched build 249 rules");
#endif
#ifdef EXPECT_RULES248
        need89(g_ui->game_st.retail_parity248 == (origin >= 248), "Continuation switched build 248 rules");
#endif
#ifdef EXPECT_RULES247
        need89(g_ui->game_st.retail_parity247 == (origin >= 247), "Continuation switched build 247 rules");
#endif
#ifdef EXPECT_RULES224
        need89(g_ui->game_st.retail_parity224 == (origin >= 224), "Continuation switched build 224 rules");
#endif
        need89(g_ui->st.current_frame == frame && sim_checksum(g_ui->st) == checksum, "Resumed world diverged from the original game");
        need89(!g_ui->rep_on && native_replay::save().empty(), "Resumed world exposed a replay with an unrelated footer");
    };
    auto saved = read222(dir + "live.sav");
    restore_game(saved);
    restored(300, first);
    advance_live223(450);
    restored(450, middle);
    auto migrated = save_game();
    start_game222();
    need89(g_ui->game_st.retail_parity223 && g_ui->rep_on, "Fresh recording control failed");
    restore_game(migrated);
    restored(450, middle);
    advance_live223(600);
    restored(600, end);

    auto replay = read222(dir + "full.rep");
    native_replay::open(replay.data(), replay.size());
    need89(native_replay::playing.rules.engine == origin && native_replay::playing.frames == 600, "Wrong replay origin or duration");
    g_ui->paused = g_ui->playback100.paused = false;
    for (int i = 1; i <= 600; ++i) {
        native_replay::step();
        if (i == 300) restored(i, first);
        if (i == 450) restored(i, middle);
    }
    restored(600, end);
    native_replay::seek(450);
    for (int i=0; native_replay::seeking && i<2000; ++i) native_replay::pump_seek();
    need89(!native_replay::seeking, "Backward seek did not finish");
    restored(450, middle);
    std::cout << "PASS origin " << origin << " recorded checksums at 300/450/600: "
              << first << " / " << middle << " / " << end
              << "; saved-game continuation, current-schema re-save, linear replay, backward seek, recording disabled after restore\n";
}
#endif

int main(int argc, char** argv) {
    try {
        need89(argc == 4, "Usage: test CORE_DIRECTORY write|read|write-continued|read-continued DIRECTORY");
        core89(argv[1]);
        const std::string dir = std::string(argv[3]) + "/";
        start_game222();
        if (std::string(argv[2]) == "write-continued") { write_continuation223(dir); return 0; }
#ifdef EXPECT_RULES223
        if (std::string(argv[2]) == "read-continued") { read_continuation223(dir); return 0; }
#endif
        if (std::string(argv[2]) == "write") {
            need89(native_replay::ENGINE == 222, "Use the 1.9.41 source to generate the fixture");
            for (int i = 0; i != 300; ++i) native_step();
            auto write = [&](const char* name, const std::vector<uint8_t>& bytes) {
                std::ofstream out(dir + name, std::ios::binary);
                out.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
                need89(out.good(), "Could not write compatibility fixture");
            };
            write("previous.sav", save_game());
            write("previous.rep", native_replay::save());
            std::ofstream hash(dir + "checksum.txt");
            hash << sim_checksum(g_ui->st) << '\n';
            need89(hash.good(), "Could not write reference checksum");
            return 0;
        }
        need89(std::string(argv[2]) == "read", "Unknown operation");
        unsigned expected{};
        std::ifstream hash(dir + "checksum.txt");
        need89(bool(hash >> expected), "Missing reference checksum");
        auto saved = read222(dir + "previous.sav"), replay = read222(dir + "previous.rep");
        restore_game(saved);
        need89(g_ui->st.current_frame == 300 && sim_checksum(g_ui->st) == expected, "Old save diverged");
        #ifdef EXPECT_RULES223
        need89(!g_ui->game_st.retail_parity223, "Old save enabled new simulation rules");
        auto continued=save_game();
        start_game222();
        need89(g_ui->game_st.retail_parity223, "New match did not enable current rules");
        restore_game(continued);
        need89(!g_ui->game_st.retail_parity223, "Resaved world lost its original rules");
#endif
        native_replay::open(replay.data(), replay.size());
        need89(native_replay::playing.rules.engine == 222, "Wrong replay engine");
        g_ui->paused = false;
        g_ui->playback100.paused = false;
        for (int i = 0; i != 300; ++i) native_replay::step();
        need89(g_ui->st.current_frame == 300 && sim_checksum(g_ui->st) == expected, "Old replay diverged");
        std::cout << "PASS 1.9.41 save migration and replay at frame 300 against the original checksum\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
