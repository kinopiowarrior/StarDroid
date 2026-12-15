#include "../native/remastered/webm.h"
#include <iostream>
int main(int argc, char** argv) {
    try {
        if (argc < 4) throw std::runtime_error("movie, output and timestamps required");
        stardroid::remastered::WebmMovie movie(argv[1]);
        std::ofstream out(argv[2], std::ios::binary);
        if (!out) throw std::runtime_error("output unavailable");
        double scale = std::min(1.0, std::sqrt(1024.0 * 1024 / (double(movie.width) * movie.height)));
        int width = std::max(1, int(movie.width * scale)), height = std::max(1, int(movie.height * scale));
        std::vector<uint32_t> pixels(size_t(width) * height);
        for (int i = 3; i < argc; ++i) {
            movie.frame(std::stoll(argv[i]), pixels.data(), width, height, width);
            out.write(reinterpret_cast<char*>(pixels.data()), pixels.size() * 4);
        }
        std::cout << width << ' ' << height << ' ' << movie.duration_ms << ' ' << movie.interval_ms << '\n';
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
