// Compare the application's production CPU material shader with pixels from
// the unmodified upstream desktop GL fragment shader. The runner supplies it.
#include "../native/remastered/lighting.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace hd = stardroid::remastered::live;
using Pixel = std::array<uint8_t, 4>;
constexpr int width = 152, height = 106;
constexpr GLenum texture_buffer = 0x8c2a;
static void check(bool ok, const char* why) {
    if (!ok) throw std::runtime_error(why);
}

static void cell_cases() {
    hd::LightingFrame frame;
    frame.reset(129, 129);
    for (int i = 0; i < 8; ++i) frame.add({54,54,12,1,1,1,1});
    // Their squares enter cell (1,1); none of their disks reach its corner.
    check(!frame.affects(64,64), "an empty diagonal cell gained an emitter");
    frame.add({65,65,2,1,1,1,1});
    check(frame.gpu_cells()[4].count == 1 && frame.gpu_cells()[4].ids[0] == 8,
          "a corner light was hidden by empty spots in other emitters' bounds");
    frame.reset(129,129);
    for (int i = 0; i < 8; ++i) frame.add({95,95,2,1,1,1,.05f});
    frame.add({65,65,2,1,1,1,1});
    const auto& full = frame.gpu_cells()[4];
    check(full.count == 8 && std::find(full.ids.begin(),full.ids.end(),8) != full.ids.end(),
          "a stronger emitter near the corner was discarded in a full tile");
    frame.reset(129,129);
    for (int i = 0; i < 512; ++i) frame.add({136,136,8,1,1,1,1});
    frame.add({128,128,2,1,1,1,1});
    check(frame.count() == 1 && frame.affects(128,128), "clipped viewport corner exhausted light slots");
}

static GLuint compile(GLenum stage, const std::string& source) {
    const GLchar* text = source.c_str();
    GLuint shader = glCreateShader(stage);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        throw std::runtime_error(log);
    }
    return shader;
}

struct Point { float x, y, radius; uint8_t r, g, b; unsigned percent; };
struct Inputs {
    hd::MaterialTexel m{{65,36,51},128,128,{0,0,0},255,0,{0,0,0},255};
    bool lit = true, flip = false;
    std::vector<Point> points;
};

class Reference {
    EGLDisplay display;
    EGLSurface surface;
    EGLContext context;
    GLuint program, inputs[6], lights, light_texture, array;
    int comparisons = 0, max_error = 0;
public:
    explicit Reference(const std::string& fragment) {
        auto platform = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(eglGetProcAddress("eglGetPlatformDisplayEXT"));
        check(platform != nullptr,"missing surfaceless EGL");
        display = platform(0x31dd,nullptr,nullptr);
        check(eglInitialize(display,nullptr,nullptr) && eglBindAPI(EGL_OPENGL_API),"desktop OpenGL unavailable");
        const EGLint config_args[] = {EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,
            EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
        EGLConfig config;
        EGLint count = 0;
        check(eglChooseConfig(display,config_args,&config,1,&count) && count == 1,"missing RGBA8 config");
        const EGLint dimensions[] = {EGL_WIDTH,width,EGL_HEIGHT,height,EGL_NONE};
        surface = eglCreatePbufferSurface(display,config,dimensions);
        context = eglCreateContext(display,config,EGL_NO_CONTEXT,nullptr);
        check(eglMakeCurrent(display,surface,surface,context),"could not activate desktop GL");
        program = glCreateProgram();
        const char* vertex = R"GLSL(#version 330 core
            out vec2 texCoord;
            flat out ivec2 lightCoord;
            uniform int pointCount;
            void main() {
                vec2 pos = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
                texCoord = pos;
                lightCoord = ivec2(0, pointCount);
                gl_Position = vec4(pos * 2.0 - 1.0, 0.0, 1.0);
            }
        )GLSL";
        glAttachShader(program,compile(GL_VERTEX_SHADER,vertex));
        glAttachShader(program,compile(GL_FRAGMENT_SHADER,fragment));
        glLinkProgram(program);
        GLint linked = 0;
        glGetProgramiv(program,GL_LINK_STATUS,&linked);
        check(linked,"could not link upstream lighting shader");
        glUseProgram(program);
        glGenVertexArrays(1,&array); glBindVertexArray(array);
        glViewport(0,0,width,height);
        glDisable(GL_DITHER);
        const char* names[] = {"spriteTex","effectTex","emissiveTex","specularTex","normalTex","ao_d_lTex"};
        glGenTextures(6,inputs);
        for (int i = 0; i < 6; ++i) {
            glUniform1i(glGetUniformLocation(program,names[i]),i);
            glActiveTexture(GL_TEXTURE0+i);
            glBindTexture(GL_TEXTURE_2D,inputs[i]);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        }
        glGenBuffers(1,&lights); glGenTextures(1,&light_texture);
        glUniform1i(glGetUniformLocation(program,"lightBuffer"),6);
        glUniform2f(glGetUniformLocation(program,"invResolution"),1.f/width,1.f/height);
        glUniform1f(glGetUniformLocation(program,"lightingScale"),2.f); // native lighting uses HD2 pixels
        glUniform1f(glGetUniformLocation(program,"spriteWidth"),1.f/width);
        std::cout << "Reference renderer: " << glGetString(GL_RENDERER) << '\n';
    }
    ~Reference() {
        eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
        eglDestroySurface(display,surface);
        eglDestroyContext(display,context);
        eglTerminate(display);
    }
    void run(const char* name, const Inputs& data) {
        hd::LightingFrame frame;
        frame.reset(width,height);
        const auto& m = data.m;
        const Pixel texels[] = {
            {m.bright[0],m.bright[1],m.bright[2],255}, {0,0,0,255},
            {m.emit[0],m.emit[1],m.emit[2],255}, {m.spec[0],m.spec[1],m.spec[2],255},
            {uint8_t(data.flip ? 255-m.nx : m.nx),m.ny,0,255}, {m.ao,m.depth,uint8_t(data.lit ? 255 : 0),255}
        };
        for (int i = 0; i < 6; ++i) {
            glActiveTexture(GL_TEXTURE0+i);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,texels[i].data());
        }
        std::vector<float> buffer;
        for (const auto& p : data.points) {
            // Align GL pixel centers to the integer HD2 sample positions.
            buffer.insert(buffer.end(),{p.x+.5f,p.y+.5f,0,p.radius,p.r/255.f,p.g/255.f,p.b/255.f,p.percent/100.f});
            frame.add({p.x,p.y,p.radius,p.r/127.5f,p.g/127.5f,p.b/127.5f,hd::authored_light_strength(p.percent)});
        }
        if (buffer.empty()) buffer.resize(8);
        glActiveTexture(GL_TEXTURE6); glBindTexture(texture_buffer,light_texture);
        glBindBuffer(texture_buffer,lights);
        glBufferData(texture_buffer,GLsizeiptr(buffer.size()*sizeof(float)),buffer.data(),GL_STREAM_DRAW);
        auto bind_table = reinterpret_cast<void(*)(GLenum,GLenum,GLuint)>(eglGetProcAddress("glTexBuffer"));
        check(bind_table != nullptr,"desktop texture buffers unavailable");
        bind_table(texture_buffer,GL_RGBA32F,lights);
        glUniform1i(glGetUniformLocation(program,"pointCount"),GLint(data.points.size()));
        glDrawArrays(GL_TRIANGLES,0,3);
        std::vector<Pixel> reference(width*height);
        glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,reference.data());
        check(glGetError()==GL_NO_ERROR,"reference draw failed");
        const uint8_t white[] = {255,255,255};
        int maximum = 0;
        for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
            const auto& pixel = reference[(height-1-y)*width+x];
            Pixel actual = texels[0];
            frame.shade(data.lit ? &m : nullptr,data.flip,0,white,x,y,actual[0],actual[1],actual[2]);
            for (int c=0;c<3;++c) maximum=std::max(maximum,std::abs(int(actual[c])-pixel[c]));
        }
        std::cout << name << ": " << maximum << " maximum channel difference\n";
        check(maximum <= 1,"application lighting exceeded the one-byte reference tolerance");
        max_error = std::max(max_error,maximum);
        ++comparisons;
    }
    void result() const {
        std::cout << "RESULT {\"passed\":true,\"referenceCases\":" << comparisons << ",\"referencePixels\":"
                  << comparisons*width*height << ",\"maxChannelError\":" << max_error << "}\n";
    }
};

int main(int argc,char** argv) try {
    check(argc == 2,"expected upstream shader path");
    cell_cases();
    std::ifstream file(argv[1]);
    check(file.good(),"upstream fragment shader unavailable");
    Reference reference({std::istreambuf_iterator<char>(file),{}});
    Inputs input;
    reference.run("flat directional",input);
    input.m.nx=220; input.m.ny=45; input.m.spec[1]=70;
    reference.run("oblique normal and green specular",input);
    input.flip=true;
    reference.run("horizontally mirrored normal",input);
    input.m.ao=0; input.m.emit[0]=43; input.m.emit[2]=65;
    reference.run("zero AO preserves emissive",input);
    input.m.ao=110; input.m.depth=215;
    input.points={{48,41,37,220,83,6,75}};
    reference.run("point intensity, radius and depth",input);
    input.m.depth=0;
    reference.run("same material at zero depth",input);
    input.points.push_back({62,65,41,0,80,210,33});
    reference.run("overlapping differently colored points",input);
    input.m.nx=145; input.m.ny=160; input.m.spec[2]=170;
    reference.run("overlapping blue specular highlights",input);
    input.lit=false;
    reference.run("unlit base under colored emitters",input);
    reference.result();
    return 0;
} catch(const std::exception& e) {
    std::cerr<<"FAIL "<<e.what()<<'\n';
    return 1;
}
