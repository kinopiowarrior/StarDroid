#ifndef STARDROID_REMASTERED_ASSETS_H
#define STARDROID_REMASTERED_ASSETS_H

// Independently implemented from documented format facts. See
// docs/REMASTERED-GRAPHICS.md for reference revisions and current scope.
// This is an offline asset reader, not a replacement for the game renderer.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace stardroid { namespace remastered {

class FormatError : public std::runtime_error {
public:
    explicit FormatError(const std::string& message) : std::runtime_error(message) {}
};

struct Limits {
    size_t max_file_bytes = 128u * 1024u * 1024u;
    uint64_t max_decoded_pixels = 16u * 1024u * 1024u;
    uint64_t max_working_pixels = 32u * 1024u * 1024u;
    uint32_t max_dimension = 16384;
    uint32_t max_frames = 8192;
};

// Pixels are straight-alpha RGBA, never premultiplied. A BMP mask is exported
// as opaque grayscale RGBA; it is a one-byte mask, not a Windows BMP image.
struct Image {
    uint32_t width = 0, height = 0;
    std::vector<uint8_t> rgba;
};

// Raw ANIM geometry uses HD (4x) coordinates in both HD and HD2 containers.
struct Frame {
    static constexpr uint32_t canvas_placed = 1;
    static constexpr uint32_t unlit = 8;
    uint16_t tex_x = 0, tex_y = 0;
    int16_t x_off = 0, y_off = 0;
    uint16_t width = 0, height = 0;
    uint32_t flags = 0;
};

struct Texture {
    uint32_t offset = 0, size = 0;
    uint16_t width = 0, height = 0;
    bool present() const { return offset != 0; }
};

// Texture-pixel coordinates, with signed offsets rounded toward minus infinity.
// Canvas dimensions are only container metadata, not a verified gameplay anchor.
struct FrameRegion {
    uint32_t tex_x = 0, tex_y = 0, width = 0, height = 0;
    int32_t x_off = 0, y_off = 0;
};

// Owns only decoded preview layers and frame metadata, never the ANIM input.
// Construct once outside the render loop. Read-only atlas access lets a renderer
// draw crops without allocating an intermediate image for every frame.
class DecodedSprite {
public:
    uint8_t scale() const { return scale_; }
    uint16_t canvas_width_hd() const { return canvas_width_; }
    uint16_t canvas_height_hd() const { return canvas_height_; }
    const std::vector<FrameRegion>& frames() const { return frames_; }
    const Image& diffuse() const { return diffuse_; }
    const Image* teamcolor() const { return teamcolor_.rgba.empty() ? nullptr : &teamcolor_; }
    // Pixel payload bytes only; excludes vector/metadata allocator overhead.
    uint64_t resident_bytes() const { return uint64_t(diffuse_.rgba.size()) + teamcolor_.rgba.size(); }
    FrameRegion frame_bounds(size_t index) const {
        if (index >= frames_.size()) throw FormatError("ANIM frame index out of range");
        return frames_[index];
    }
    // Unlit, straight-alpha preview. Team colors multiply the diffuse RGB under
    // the teamcolor red-channel mask, preserving diffuse alpha.
    Image frame_image(size_t index,
        std::optional<std::array<uint8_t, 3>> team_color = std::nullopt) const {
        const FrameRegion r = frame_bounds(index);
        if (!r.width || !r.height) return {};
        const uint64_t output_pixels = uint64_t(r.width) * r.height;
        if (resident_bytes() / 4 + output_pixels > max_working_pixels_)
            throw FormatError("ANIM preview exceeds working pixel limit");
        Image out{r.width, r.height, std::vector<uint8_t>(size_t(output_pixels) * 4)};
        const Image* mask = team_color ? teamcolor() : nullptr;
        for (uint32_t y = 0; y < r.height; ++y) {
            for (uint32_t x = 0; x < r.width; ++x) {
                const size_t src = (size_t(r.tex_y + y) * diffuse_.width + r.tex_x + x) * 4;
                const size_t dst = (size_t(y) * out.width + x) * 4;
                for (unsigned c = 0; c < 4; ++c) out.rgba[dst + c] = diffuse_.rgba[src + c];
                if (mask) {
                    const size_t at = (size_t(r.tex_y + y) * mask->width + r.tex_x + x) * 4;
                    const unsigned amount = mask->rgba[at];
                    for (unsigned c = 0; c < 3; ++c) {
                        const unsigned original = diffuse_.rgba[src + c];
                        const unsigned factor = 255 * (255 - amount) + (*team_color)[c] * amount;
                        out.rgba[dst + c] = uint8_t((original * factor + 32512) / 65025);
                    }
                }
            }
        }
        return out;
    }

private:
    friend class Anim;
    DecodedSprite() = default;
    uint8_t scale_ = 0;
    uint16_t canvas_width_ = 0, canvas_height_ = 0;
    uint64_t max_working_pixels_ = 0;
    std::vector<FrameRegion> frames_;
    Image diffuse_, teamcolor_;
};

class Anim {
public:
    // Terrain and interface containers embed the same DDS payload as ANIM.
    // Keep one checked decoder so both paths use identical BC1/BC3 semantics.
    static Image decode_dds(std::vector<uint8_t> data, Limits limits = {}) {
        if (data.size() > limits.max_file_bytes) throw FormatError("DDS exceeds input byte limit");
        Anim input(std::move(data), limits);
        input.span(0, 128, "DDS header");
        const uint32_t width = input.u32(16), height = input.u32(12);
        input.dimensions(width, height);
        if (width > 65535 || height > 65535) throw FormatError("DDS dimensions exceed descriptor range");
        input.textures_.push_back({0, uint32_t(input.data_.size()), uint16_t(width), uint16_t(height)});
        return input.decode_texture(0);
    }

    static Anim parse(std::vector<uint8_t> data, Limits limits = {}) {
        if (data.size() > limits.max_file_bytes) throw FormatError("ANIM exceeds input byte limit");
        Anim out(std::move(data), limits);
        out.read();
        return out;
    }

    // Borrow a read-only mapping while retaining its lifetime. Only metadata
    // pages are touched at load; frame decoding faults in the required blocks.
    static Anim parse_view(const uint8_t* data, size_t size, std::shared_ptr<const void> owner,
                           Limits limits = {}) {
        if (!data || !owner || size > limits.max_file_bytes) throw FormatError("Invalid ANIM mapping");
        Anim out({}, limits);
        out.data_.external = data; out.data_.external_size = size; out.data_.owner = std::move(owner);
        out.read();
        return out;
    }

    uint8_t scale() const { return scale_; }
    uint16_t canvas_width_hd() const { return canvas_width_; }
    uint16_t canvas_height_hd() const { return canvas_height_; }
    const std::vector<Frame>& frames() const { return frames_; }
    const std::vector<std::string>& layer_names() const { return names_; }
    const std::vector<Texture>& textures() const { return textures_; }

    FrameRegion frame_bounds(size_t index) const {
        if (index >= frames_.size()) throw FormatError("ANIM frame index out of range");
        const Frame& f = frames_[index];
        const uint32_t div = scale_ == 2 ? 2 : 1;
        return {f.tex_x / div, f.tex_y / div, f.width / div, f.height / div,
            floor_div(f.x_off, div), floor_div(f.y_off, div)};
    }

    bool has_layer(const std::string& name) const {
        for(size_t i=0;i<names_.size();++i)if(names_[i]==name && textures_[i].present())return true;
        return false;
    }
    Image decode_frame_layer(const std::string& name,size_t frame) const {
        return decode_texture(layer_index(name),frame_bounds(frame));
    }
    // Share the checked BC1/BC3 decoder with packed sprite storage. Callers
    // receive row-major crop indices; no intermediate RGBA image is allocated.
    template<class WritePixel>
    void visit_frame_layer(const std::string& name,size_t frame,WritePixel&& write) const {
        decode_texture_pixels(layer_index(name),frame_bounds(frame),std::forward<WritePixel>(write));
    }


    Image decode_layer(const std::string& name) const {
        return decode_texture(layer_index(name));
    }

    DecodedSprite decode_sprite(bool include_teamcolor = true) const {
        const size_t diffuse_id = layer_index("diffuse");
        size_t team_id = names_.size();
        if (include_teamcolor) {
            for (size_t i = 0; i < names_.size(); ++i)
                if (names_[i] == "teamcolor" && textures_[i].present()) team_id = i;
        }
        uint64_t pixels = uint64_t(textures_[diffuse_id].width) * textures_[diffuse_id].height;
        if (team_id < names_.size()) pixels += uint64_t(textures_[team_id].width) * textures_[team_id].height;
        if (pixels > limits_.max_working_pixels)
            throw FormatError("ANIM decoded sprite exceeds working pixel limit");
        DecodedSprite out;
        out.scale_ = scale_;
        out.canvas_width_ = canvas_width_; out.canvas_height_ = canvas_height_;
        out.max_working_pixels_ = limits_.max_working_pixels;
        out.frames_.reserve(frames_.size());
        for (size_t i = 0; i < frames_.size(); ++i) out.frames_.push_back(frame_bounds(i));
        out.diffuse_ = decode_texture(diffuse_id);
        if (team_id < names_.size()) out.teamcolor_ = decode_texture(team_id);
        return out;
    }

    DecodedSprite decode_frame(size_t index, bool include_teamcolor = true) const {
        const auto region = frame_bounds(index);
        DecodedSprite out;
        out.scale_ = scale_;out.canvas_width_=canvas_width_;out.canvas_height_=canvas_height_;
        out.max_working_pixels_=limits_.max_working_pixels;
        auto local=region;local.tex_x=local.tex_y=0;out.frames_.push_back(local);
        if (!region.width || !region.height) return out;
        if (uint64_t(region.width)*region.height*(include_teamcolor?2:1)>limits_.max_working_pixels)
            throw FormatError("ANIM frame exceeds working pixel limit");
        out.diffuse_=decode_texture(layer_index("diffuse"),region);
        if(include_teamcolor)for(size_t i=0;i<names_.size();++i)
            if(names_[i]=="teamcolor" && textures_[i].present())out.teamcolor_=decode_texture(i,region);
        return out;
    }

    // Convenience path for a single preview. For animation or rendering, retain
    // decode_sprite() instead so the atlases are not decompressed every frame.
    Image frame_image(size_t index,
        std::optional<std::array<uint8_t, 3>> team_color = std::nullopt) const {
        const FrameRegion region = frame_bounds(index);
        if (!region.width || !region.height) return {};
        return decode_sprite(bool(team_color)).frame_image(index, team_color);
    }

private:
    struct Input {
        std::vector<uint8_t> owned;
        const uint8_t* external = nullptr;
        size_t external_size = 0;
        std::shared_ptr<const void> owner;
        explicit Input(std::vector<uint8_t> data) : owned(std::move(data)) {}
        size_t size() const { return external ? external_size : owned.size(); }
        uint8_t operator[](size_t i) const { return external ? external[i] : owned[i]; }
    } data_;
    Limits limits_;
    uint8_t scale_ = 0;
    uint16_t canvas_width_ = 0, canvas_height_ = 0;
    std::vector<std::string> names_;
    std::vector<Texture> textures_;
    std::vector<Frame> frames_;

    Anim(std::vector<uint8_t> data, Limits limits) : data_(std::move(data)), limits_(limits) {}

    void span(uint64_t offset, uint64_t size, const char* context) const {
        if (offset > data_.size() || size > uint64_t(data_.size()) - offset)
            throw FormatError(std::string(context) + " is truncated or outside the file");
    }
    uint16_t u16(size_t at) const {
        span(at, 2, "16-bit field");
        return uint16_t(data_[at]) | (uint16_t(data_[at + 1]) << 8);
    }
    int16_t i16(size_t at) const {
        const uint16_t u = u16(at);
        return u <= 32767 ? int16_t(u) : int16_t(int32_t(u) - 65536);
    }
    uint32_t u32(size_t at) const {
        span(at, 4, "32-bit field");
        return uint32_t(data_[at]) | (uint32_t(data_[at + 1]) << 8) |
            (uint32_t(data_[at + 2]) << 16) | (uint32_t(data_[at + 3]) << 24);
    }
    static int32_t floor_div(int32_t value, uint32_t div) {
        return value >= 0 ? value / int32_t(div) : -int32_t((uint32_t(-value) + div - 1) / div);
    }
    void dimensions(uint32_t width, uint32_t height) const {
        if (!width || !height || width > limits_.max_dimension || height > limits_.max_dimension)
            throw FormatError("Invalid or oversized texture dimensions");
        const uint64_t pixels = uint64_t(width) * height;
        if (pixels > limits_.max_decoded_pixels || pixels > std::numeric_limits<size_t>::max() / 4)
            throw FormatError("Texture exceeds decoded pixel limit");
    }
    Image allocate(uint32_t width, uint32_t height) const {
        dimensions(width, height);
        return {width, height, std::vector<uint8_t>(size_t(width) * height * 4, 0)};
    }
    size_t layer_index(const std::string& name) const {
        for (size_t i = 0; i < names_.size(); ++i) {
            if (names_[i] == name) {
                if (!textures_[i].present()) throw FormatError("ANIM layer is absent: " + name);
                return i;
            }
        }
        throw FormatError("ANIM layer not found: " + name);
    }
    static bool overlaps(uint64_t a, uint64_t alen, uint64_t b, uint64_t blen) {
        return alen && blen && a < b + blen && b < a + alen;
    }

    void read() {
        span(0, 0x14c + 12, "ANIM header");
        if (u32(0) != 0x4d494e41u) throw FormatError("Not an ANIM file");
        scale_ = data_[4];
        if (data_[5] != 2 || (scale_ != 2 && scale_ != 4))
            throw FormatError("Unsupported ANIM variant; only single-entry HD2/HD is supported");
        const uint16_t layers = u16(8), entries = u16(10);
        if (layers == 0 || layers > 10) throw FormatError("Invalid ANIM layer count");
        if (entries != 1) throw FormatError("Unsupported ANIM entry count");
        const uint64_t metadata_end = 0x14c + 12 + uint64_t(layers) * 12;
        span(0, metadata_end, "ANIM texture descriptors");
        for (size_t i = 0; i < layers; ++i) {
            std::string name;
            for (size_t j = 0; j < 32 && data_[12 + i * 32 + j]; ++j) {
                const uint8_t value = data_[12 + i * 32 + j];
                if (value < 32 || value > 126) throw FormatError("Invalid ANIM layer name");
                name.push_back(char(value));
            }
            if (name.empty() || std::find(names_.begin(), names_.end(), name) != names_.end())
                throw FormatError("Empty or duplicate ANIM layer name");
            names_.push_back(name);
        }
        const uint16_t count = u16(0x14c);
        if (!count || count > limits_.max_frames) throw FormatError("Invalid or oversized ANIM frame count");
        if (u16(0x14e) != 0xffff) throw FormatError("ANIM reference entries are not supported");
        canvas_width_ = u16(0x150);
        canvas_height_ = u16(0x152);
        const uint32_t frame_offset = u32(0x154);
        const uint64_t frame_bytes = uint64_t(count) * 16;
        if (frame_offset < metadata_end) throw FormatError("ANIM frame table overlaps metadata");
        span(frame_offset, frame_bytes, "ANIM frame table");
        for (size_t i = 0; i < layers; ++i) {
            const size_t at = 0x158 + i * 12;
            Texture tex{u32(at), u32(at + 4), u16(at + 8), u16(at + 10)};
            if (tex.present()) {
                dimensions(tex.width, tex.height);
                if (tex.size < 4 || tex.offset < metadata_end)
                    throw FormatError("Invalid ANIM texture span");
                span(tex.offset, tex.size, "ANIM texture");
                if (overlaps(tex.offset, tex.size, frame_offset, frame_bytes))
                    throw FormatError("ANIM texture overlaps frame table");
                for (const Texture& other : textures_)
                    if (other.present() && overlaps(tex.offset, tex.size, other.offset, other.size))
                        throw FormatError("Overlapping ANIM texture payloads are not supported");
            } else if (tex.size != 0) {
                throw FormatError("Absent ANIM texture has nonzero size");
            }
            textures_.push_back(tex);
        }
        for (size_t i = 0; i < count; ++i) {
            const size_t at = size_t(frame_offset) + i * 16;
            frames_.push_back({u16(at), u16(at + 2), i16(at + 4), i16(at + 6),
                u16(at + 8), u16(at + 10), u32(at + 12)});
            const FrameRegion r = frame_bounds(i);
            if (!r.width || !r.height) continue;
            for (const Texture& tex : textures_)
                if (tex.present() && (uint64_t(r.tex_x) + r.width > tex.width ||
                    uint64_t(r.tex_y) + r.height > tex.height))
                    throw FormatError("ANIM frame crop is outside a texture");
        }
    }

    static std::array<uint8_t, 4> color565(uint16_t value) {
        const unsigned r = (value >> 11) & 31, g = (value >> 5) & 63, b = value & 31;
        return {uint8_t((r << 3) | (r >> 2)), uint8_t((g << 2) | (g >> 4)),
            uint8_t((b << 3) | (b >> 2)), 255};
    }

    Image decode_texture(size_t index, std::optional<FrameRegion> crop = std::nullopt) const {
        Image result;
        decode_texture_pixels(index,crop,[&](size_t pixel,uint8_t r,uint8_t g,uint8_t b,uint8_t a) {
            auto* out=result.rgba.data()+pixel*4;out[0]=r;out[1]=g;out[2]=b;out[3]=a;
        },&result);
        return result;
    }
    template<class WritePixel>
    void decode_texture_pixels(size_t index,std::optional<FrameRegion> crop,WritePixel&& write,
                               Image* destination=nullptr) const {
        const Texture& tex = textures_.at(index);
        const uint32_t rx=crop?crop->tex_x:0, ry=crop?crop->tex_y:0;
        const uint32_t rw=crop?crop->width:tex.width, rh=crop?crop->height:tex.height;
        if (!rw || !rh || uint64_t(rx)+rw>tex.width || uint64_t(ry)+rh>tex.height)
            throw FormatError("DDS crop is outside texture");
        dimensions(rw,rh);
        const size_t base = tex.offset;
        const uint32_t magic = u32(base);
        if (magic == 0x20504d42u) {
            const uint64_t pixels = uint64_t(tex.width) * tex.height;
            if (4 + pixels > tex.size) throw FormatError("Truncated ANIM BMP mask");
            if(destination)*destination=allocate(rw,rh);
            for (uint32_t y=0;y<rh;++y)for(uint32_t x=0;x<rw;++x) {
                const size_t i=size_t(y)*rw+x;
                const uint8_t mask=data_[base+4+size_t(ry+y)*tex.width+rx+x];
                write(i,mask,mask,mask,uint8_t(255));
            }
            return;
        }
        if (magic != 0x20534444u) throw FormatError("Unsupported ANIM texture encoding");
        if (tex.size < 128) throw FormatError("Truncated DDS header");
        if (u32(base + 4) != 124 || u32(base + 76) != 32)
            throw FormatError("Invalid DDS header sizes");
        const uint32_t width = u32(base + 16), height = u32(base + 12);
        dimensions(width, height);
        if (width != tex.width || height != tex.height)
            throw FormatError("DDS dimensions disagree with ANIM descriptor");
        if (u32(base + 24) > 1 || u32(base + 112) != 0)
            throw FormatError("DDS arrays, cubemaps, and volume textures are unsupported");
        if (!(u32(base + 80) & 4)) throw FormatError("Only block-compressed DDS textures are supported");
        const uint32_t fourcc = u32(base + 84);
        const bool bc2 = fourcc == 0x33545844u;
        const bool bc3 = fourcc == 0x35545844u;
        if (!bc2 && !bc3 && fourcc != 0x31545844u)
            throw FormatError("Unsupported DDS FourCC; expected DXT1, DXT3 or DXT5");
        const uint32_t block_bytes = bc2 || bc3 ? 16 : 8;
        const uint32_t mips = std::max(1u, u32(base + 28));
        uint32_t max_mips = 1;
        for (uint32_t dim = std::max(width, height); dim > 1; dim >>= 1) ++max_mips;
        if (mips > max_mips) throw FormatError("Invalid DDS mip count");
        uint64_t needed = 128;
        uint32_t mw = width, mh = height;
        for (uint32_t i = 0; i < mips; ++i) {
            needed += uint64_t((mw + 3) / 4) * ((mh + 3) / 4) * block_bytes;
            mw = std::max(1u, mw / 2); mh = std::max(1u, mh / 2);
        }
        if (needed > tex.size) throw FormatError("Truncated DDS block or mip data");
        if(destination)*destination=allocate(rw,rh);
        for (uint32_t by = ry/4; by < (ry+rh+3)/4; ++by) {
            for (uint32_t bx = rx/4; bx < (rx+rw+3)/4; ++bx) {
                const size_t block=base+128+(size_t(by)*((width+3)/4)+bx)*block_bytes;
                std::array<uint8_t, 8> alpha{};
                uint64_t alpha_bits = 0;
                if (bc3) {
                    alpha[0] = data_[block]; alpha[1] = data_[block + 1];
                    if (alpha[0] > alpha[1]) {
                        for (unsigned j = 1; j <= 6; ++j)
                            alpha[j + 1] = uint8_t(((7 - j) * alpha[0] + j * alpha[1]) / 7);
                    } else {
                        for (unsigned j = 1; j <= 4; ++j)
                            alpha[j + 1] = uint8_t(((5 - j) * alpha[0] + j * alpha[1]) / 5);
                        alpha[6] = 0; alpha[7] = 255;
                    }
                    for (unsigned j = 0; j < 6; ++j) alpha_bits |= uint64_t(data_[block + 2 + j]) << (8 * j);
                }
                const size_t color_at = block + block_bytes - 8;
                const uint16_t c0 = u16(color_at), c1 = u16(color_at + 2);
                std::array<std::array<uint8_t, 4>, 4> colors{};
                colors[0] = color565(c0); colors[1] = color565(c1);
                if (bc2 || bc3 || c0 > c1) {
                    for (unsigned c = 0; c < 3; ++c) {
                        colors[2][c] = uint8_t((2 * unsigned(colors[0][c]) + colors[1][c]) / 3);
                        colors[3][c] = uint8_t((unsigned(colors[0][c]) + 2 * colors[1][c]) / 3);
                    }
                    colors[2][3] = colors[3][3] = 255;
                } else {
                    for (unsigned c = 0; c < 3; ++c)
                        colors[2][c] = uint8_t((unsigned(colors[0][c]) + colors[1][c]) / 2);
                    colors[2][3] = 255; // BC1 entry 3 remains transparent black.
                }
                uint32_t color_bits = u32(color_at + 4);
                for (unsigned p = 0; p < 16; ++p) {
                    const auto& pixel = colors[(color_bits >> (2 * p)) & 3];
                    const uint32_t x = bx * 4 + p % 4, y = by * 4 + p / 4;
                    if (x < rx || y < ry || x >= rx+rw || y >= ry+rh) continue;
                    const size_t dst=size_t(y-ry)*rw+x-rx;
                    uint8_t coverage = pixel[3];
                    if (bc2) coverage = uint8_t(((data_[block + p / 2] >> (4 * (p % 2))) & 15) * 17);
                    if (bc3) coverage = alpha[(alpha_bits >> (3 * p)) & 7];
                    write(dst,pixel[0],pixel[1],pixel[2],coverage);
                }
            }
        }
        return;
    }
};

}} // namespace stardroid::remastered
#endif
