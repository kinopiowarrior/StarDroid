#pragma once
#include <cstdlib>
#include <fstream>
#include <vector>
#include <string>

// Test-only input to the Android command-card verifier. Slots come from the
// original BUTTONSET table; callers specify the icons available in this state.
inline void emit_card215(const std::string& name, int retail_set,
                         const std::vector<int>& enabled,
                         const std::vector<int>& disabled = {}) {
    const char* directory = std::getenv("STARDROID_CARD_DUMP");
    if (!directory || !*directory) return;
    g_ui->refresh_card();
    const auto* showing = g_ui->primary_selected();
    if (name.empty() || name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-_") != std::string::npos)
        throw std::runtime_error("Unsafe test case name: " + name);
    std::string path = std::string(directory) + "/" + name + ".tsv";
    if (std::ifstream(path).good()) throw std::runtime_error("Duplicate card test: " + name);
    std::ofstream output(path, std::ios::binary);
    output.exceptions(std::ios::badbit | std::ios::failbit);
    output << (showing ? int(showing->unit_type->id) : -1) << '\t' << g_ui->cursor()
           << '\t' << retail_set << '\t';
    for (int icon : enabled) output << icon << ' ';
    output << '\t';
    for (int icon : disabled) output << icon << ' ';
    output << '\n' << g_ui->card_text.c_str();
}
