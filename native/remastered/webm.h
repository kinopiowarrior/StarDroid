#pragma once
// Local WebM/VP8/VP9 presentation. No game or simulation state is touched.
#include <vpx/vpx_decoder.h>
#include <vpx/vp8dx.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace stardroid { namespace remastered {
class WebmMovie {
    struct Element { uint64_t id; size_t begin, end; };
    struct Packet { size_t begin, size; int64_t time; uint64_t track; size_t alpha_begin = 0, alpha_size = 0; };
    std::vector<uint8_t> bytes;
    std::vector<Packet> packets;
    uint64_t scale_ns = 1000000, video_track = 0, default_ns = 0;
    double duration_ticks = 0;
    vpx_codec_ctx_t decoder{}, alpha_decoder{};
    bool has_alpha = false, alpha_initialized = false, vp8 = false;
    bool initialized = false;
    size_t next_packet = 0;
    vpx_image_t* image = nullptr;
    vpx_image_t* alpha_image = nullptr;

    [[noreturn]] static void invalid(const char* message) { throw std::runtime_error(message); }
    uint64_t vint(size_t& at, size_t end, bool id = false, bool* unknown = nullptr) const {
        if (at >= end) invalid("Truncated WebM integer");
        uint8_t first = bytes[at++], mask = 0x80;
        unsigned count = 1;
        while (count <= 8 && !(first & mask)) { mask >>= 1; ++count; }
        if (count > 8 || (id && count > 4) || count - 1 > end - at) invalid("Invalid WebM integer");
        uint64_t value = id ? first : first & (mask - 1);
        for (unsigned i = 1; i < count; ++i) value = (value << 8) | bytes[at++];
        if (unknown) *unknown = !id && value == ((uint64_t(1) << (count * 7)) - 1);
        return value;
    }
    Element element(size_t& at, size_t end) const {
        uint64_t id = vint(at, end, true);
        bool unknown = false;
        uint64_t size = vint(at, end, false, &unknown);
        if (unknown) size = end - at;
        if (size > end - at) invalid("Truncated WebM element");
        Element out{id, at, at + size};
        at = out.end;
        return out;
    }
    uint64_t integer(const Element& e) const {
        if (e.end - e.begin > 8) invalid("Invalid WebM unsigned integer");
        uint64_t value = 0;
        for (size_t i = e.begin; i < e.end; ++i) value = (value << 8) | bytes[i];
        return value;
    }
    double number(const Element& e) const {
        uint64_t value = integer(e);
        if (e.end - e.begin == 4) { uint32_t raw = uint32_t(value); float n; std::memcpy(&n, &raw, 4); return n; }
        if (e.end - e.begin == 8) { double n; std::memcpy(&n, &value, 8); return n; }
        invalid("Invalid WebM float");
    }
    std::string text(const Element& e) const { return std::string(bytes.begin() + e.begin, bytes.begin() + e.end); }
    void info(const Element& parent) {
        for (size_t at = parent.begin; at < parent.end;) {
            auto e = element(at, parent.end);
            if (e.id == 0x2ad7b1) scale_ns = integer(e);
            if (e.id == 0x4489) duration_ticks = number(e);
        }
    }
    void track(const Element& parent) {
        uint64_t id = 0, type = 0, w = 0, h = 0, ns = 0, alpha = 0;
        std::string codec;
        for (size_t at = parent.begin; at < parent.end;) {
            auto e = element(at, parent.end);
            if (e.id == 0xd7) id = integer(e);
            if (e.id == 0x83) type = integer(e);
            if (e.id == 0x86) codec = text(e);
            if (e.id == 0x23e383) ns = integer(e);
            if (e.id == 0xe0) for (size_t p = e.begin; p < e.end;) {
                auto child = element(p, e.end);
                if (child.id == 0xb0) w = integer(child);
                if (child.id == 0xba) h = integer(child);
                if (child.id == 0x53c0) alpha = integer(child);
            }
        }
        if (type != 1 || video_track) return;
        if (!id || (codec != "V_VP9" && codec != "V_VP8") || w < 1 || h < 1 || w > 4096 || h > 4096 || w * h > 4 * 1024 * 1024)
            invalid("Unsupported WebM video track");
        video_track = id; width = int(w); height = int(h); default_ns = ns; has_alpha = alpha != 0; vp8 = codec == "V_VP8";
    }
    void tracks(const Element& parent) {
        for (size_t at = parent.begin; at < parent.end;) { auto e = element(at, parent.end); if (e.id == 0xae) track(e); }
    }
    void block(const Element& e, int64_t timecode) {
        size_t at = e.begin;
        uint64_t id = vint(at, e.end);
        if (video_track && id != video_track) return;
        if (e.end - at < 3) invalid("Truncated WebM video block");
        int16_t delta = int16_t(uint16_t(bytes[at] << 8) | bytes[at + 1]);
        uint8_t flags = bytes[at + 2]; at += 3;
        if (flags & 6) invalid("Unsupported laced WebM video block");
        if (packets.size() >= 100000 || at == e.end) invalid("Invalid WebM packet count");
        packets.push_back({at, e.end - at, timecode + delta, id});
    }
    void cluster(const Element& parent) {
        int64_t timecode = 0;
        // Timecode is normally first; parse it independently so element ordering is immaterial.
        for (size_t at = parent.begin; at < parent.end;) {
            auto e = element(at, parent.end);
            if (e.id == 0xe7) { uint64_t n = integer(e); if (n > uint64_t(INT64_MAX / 2)) invalid("Invalid WebM timecode"); timecode = int64_t(n); }
        }
        for (size_t at = parent.begin; at < parent.end;) {
            auto e = element(at, parent.end);
            if (e.id == 0xa3) block(e, timecode);
            if (e.id == 0xa0) {
                size_t previous = packets.size();
                Element addition{0,0,0};
                for (size_t p = e.begin; p < e.end;) {
                    auto b = element(p, e.end);
                    if (b.id == 0xa1) block(b, timecode);
                    if (b.id == 0x75a1) addition = b;
                }
                if (packets.size() == previous + 1 && addition.id) {
                    for (size_t p = addition.begin; p < addition.end;) {
                        auto more = element(p, addition.end);
                        if (more.id != 0xa6) continue;
                        uint64_t id = 1; Element data{0,0,0};
                        for (size_t q = more.begin; q < more.end;) {
                            auto b = element(q, more.end);
                            if (b.id == 0xee) id = integer(b);
                            if (b.id == 0xa5) data = b;
                        }
                        if (id == 1 && data.id) { packets.back().alpha_begin = data.begin; packets.back().alpha_size = data.end - data.begin; }
                    }
                }
            }
        }
    }
    void segment(const Element& parent) {
        for (size_t at = parent.begin; at < parent.end;) {
            auto e = element(at, parent.end);
            if (e.id == 0x1549a966) info(e);
            else if (e.id == 0x1654ae6b) tracks(e);
            else if (e.id == 0x1f43b675) cluster(e);
        }
    }
    void reset() {
        if (initialized) { vpx_codec_destroy(&decoder); initialized = false; }
        if (alpha_initialized) { vpx_codec_destroy(&alpha_decoder); alpha_initialized = false; }
        decoder = {}; alpha_decoder = {};
        vpx_codec_dec_cfg_t config{};
        config.threads = 1; config.w = unsigned(width); config.h = unsigned(height);
        if (vpx_codec_dec_init(&decoder, vp8 ? vpx_codec_vp8_dx() : vpx_codec_vp9_dx(), &config, 0) != VPX_CODEC_OK) invalid("Cannot initialize WebM decoder");
        initialized = true;
        if (has_alpha) {
            if (vpx_codec_dec_init(&alpha_decoder, vp8 ? vpx_codec_vp8_dx() : vpx_codec_vp9_dx(), &config, 0) != VPX_CODEC_OK) {
                vpx_codec_destroy(&decoder); initialized = false; invalid("Cannot initialize WebM alpha decoder");
            }
            alpha_initialized = true;
        }
        next_packet = 0; image = nullptr; alpha_image = nullptr;
    }
    static int clamp(int n) { return std::max(0, std::min(255, n)); }
    uint32_t pixel(unsigned x, unsigned y) const {
        const auto* img = image;
        int a = img->planes[0][y * img->stride[0] + x];
        int b = img->planes[1][(y >> img->y_chroma_shift) * img->stride[1] + (x >> img->x_chroma_shift)];
        int c = img->planes[2][(y >> img->y_chroma_shift) * img->stride[2] + (x >> img->x_chroma_shift)];
        int r, g, blue;
        if (img->cs == VPX_CS_SRGB) { r = c; g = a; blue = b; }
        else {
            int u = b - 128, v = c - 128;
            bool bt709 = img->cs == VPX_CS_BT_709;
            if (img->range == VPX_CR_FULL_RANGE) {
                r = a + ((bt709 ? 403 : 359) * v + 128) / 256;
                g = a - ((bt709 ? 48 : 88) * u + (bt709 ? 120 : 183) * v + 128) / 256;
                blue = a + ((bt709 ? 475 : 454) * u + 128) / 256;
            } else {
                int y1 = 298 * (a - 16);
                r = (y1 + (bt709 ? 459 : 409) * v + 128) >> 8;
                g = (y1 - (bt709 ? 55 : 100) * u - (bt709 ? 136 : 208) * v + 128) >> 8;
                blue = (y1 + (bt709 ? 541 : 516) * u + 128) >> 8;
            }
        }
        uint32_t alpha = alpha_image ? alpha_image->planes[0][y * alpha_image->stride[0] + x] : 255;
        return alpha << 24 | uint32_t(clamp(r)) << 16 | uint32_t(clamp(g)) << 8 | uint32_t(clamp(blue));
    }
public:
    int width = 0, height = 0, duration_ms = 0, interval_ms = 67;
    explicit WebmMovie(const std::string& path) {
        std::ifstream f(path, std::ios::binary | std::ios::ate);
        if (!f) invalid("Cannot open WebM");
        auto length = f.tellg();
        if (length < 16 || length > 64 * 1024 * 1024) invalid("Invalid WebM size");
        bytes.resize(size_t(length)); f.seekg(0);
        if (!f.read(reinterpret_cast<char*>(bytes.data()), length)) invalid("Cannot read WebM");
        bool found = false;
        for (size_t at = 0; at < bytes.size();) {
            auto e = element(at, bytes.size());
            if (e.id == 0x18538067) { segment(e); found = true; }
        }
        if (!found || !video_track || !scale_ns || scale_ns > 1000000000) invalid("Invalid WebM movie");
        packets.erase(std::remove_if(packets.begin(), packets.end(), [&](const Packet& p) { return p.track != video_track; }), packets.end());
        if (packets.empty()) invalid("Empty WebM movie");
        int64_t last = -1, minimum_delta = std::numeric_limits<int64_t>::max();
        for (auto& p : packets) {
            double milliseconds = double(p.time) * scale_ns / 1000000.0;
            if (!std::isfinite(milliseconds) || milliseconds < 0 || milliseconds > 600000) invalid("Invalid WebM timestamps");
            p.time = int64_t(std::llround(milliseconds));
            if (p.time < last) invalid("Out-of-order WebM timestamps");
            if (last >= 0 && p.time > last) minimum_delta = std::min(minimum_delta, p.time - last);
            last = p.time;
        }
        double interval = default_ns ? double(default_ns) / 1000000.0 : minimum_delta == std::numeric_limits<int64_t>::max() ? 67 : double(minimum_delta);
        interval_ms = std::max(1, std::min(1000, int(std::llround(interval))));
        double length_ms = duration_ticks * scale_ns / 1000000.0;
        if (!std::isfinite(length_ms) || length_ms < 0 || length_ms > 600000) invalid("Invalid WebM duration");
        duration_ms = std::max(int(packets.back().time) + interval_ms, int(std::llround(length_ms)));
        reset();
    }
    // The ordinary rate needs no index. Supply authored packet boundaries when
    // rounding to the nominal interval would miss a variable-rate frame.
    std::vector<int> scheduling_metadata() const {
        std::vector<int> info{width, height, duration_ms, interval_ms};
        if (std::any_of(packets.begin(), packets.end(), [&](const Packet& p){ return p.time % interval_ms != 0; })) {
            for (const auto& p : packets) {
                if (info.size() == 4 || info.back() != p.time) info.push_back(int(p.time));
            }
        }
        return info;
    }
    WebmMovie(const WebmMovie&) = delete;
    WebmMovie& operator=(const WebmMovie&) = delete;
    ~WebmMovie() { if (initialized) vpx_codec_destroy(&decoder); if (alpha_initialized) vpx_codec_destroy(&alpha_decoder); }
    void frame(int64_t time_ms, uint32_t* out, int out_width, int out_height, size_t stride_words, bool rgba = false) {
        if (!out || out_width < 1 || out_height < 1 || (int64_t)out_width * out_height > 1024 * 1024 || stride_words < size_t(out_width)) invalid("Invalid WebM output buffer");
        time_ms = std::max<int64_t>(0, std::min<int64_t>(duration_ms - 1, time_ms));
        size_t desired = size_t(std::upper_bound(packets.begin(), packets.end(), time_ms, [](int64_t n, const Packet& p) { return n < p.time; }) - packets.begin());
        desired = std::max<size_t>(1, desired);
        if (desired < next_packet) reset();
        while (next_packet < desired || !image) {
            if (next_packet >= packets.size()) invalid("WebM has no visible frame");
            const auto& p = packets[next_packet++];
            if (vpx_codec_decode(&decoder, bytes.data() + p.begin, unsigned(p.size), nullptr, 0) != VPX_CODEC_OK) invalid("Cannot decode WebM frame");
            vpx_codec_iter_t iterator = nullptr;
            while (auto* decoded = vpx_codec_get_frame(&decoder, &iterator)) image = decoded;
            if (has_alpha) {
                if (!p.alpha_size || vpx_codec_decode(&alpha_decoder, bytes.data() + p.alpha_begin, unsigned(p.alpha_size), nullptr, 0) != VPX_CODEC_OK)
                    invalid("Cannot decode WebM alpha frame");
                iterator = nullptr;
                while (auto* decoded = vpx_codec_get_frame(&alpha_decoder, &iterator)) alpha_image = decoded;
            }
        }
        if (!image || (image->fmt & VPX_IMG_FMT_HIGHBITDEPTH) || image->d_w != unsigned(width) || image->d_h != unsigned(height)
            || image->x_chroma_shift > 1 || image->y_chroma_shift > 1) invalid("Unsupported WebM frame format");
        if (has_alpha && (!alpha_image || alpha_image->d_w != unsigned(width) || alpha_image->d_h != unsigned(height)
            || (alpha_image->fmt & VPX_IMG_FMT_HIGHBITDEPTH))) invalid("Invalid WebM alpha image");
        for (int y = 0; y < out_height; ++y) for (int x = 0; x < out_width; ++x) {
            uint32_t p = pixel(unsigned(uint64_t(x) * width / out_width), unsigned(uint64_t(y) * height / out_height));
            if (rgba) {
                unsigned a = p >> 24;
                unsigned r = ((p >> 16) & 255) * a / 255, g = ((p >> 8) & 255) * a / 255, b = (p & 255) * a / 255;
                p = a << 24 | b << 16 | g << 8 | r;
            }
            out[size_t(y) * stride_words + x] = p;
        }
    }
};
}} // namespace stardroid::remastered
