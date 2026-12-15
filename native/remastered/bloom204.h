// Optional render-thread resources, included inside gpu_renderer.cpp's private namespace.
struct Bloom204 {
  // The mobile pass uses the upstream resolve's emissive RGB and tone curve.
  // Two quarter-size images replace its two full-size blur images.
  static constexpr size_t byteLimit = 12u << 20;
  static constexpr unsigned pixelLimit = 512u * 288u;
  GLuint emission = 0, small[2]{}, fbo = 0, filter = 0, resolve = 0;
  GLint filterStep = -1, filterMode = -1, filterExtent = -1, sourceExtent = -1;
  int width = 0, height = 0, lowWidth = 0, lowHeight = 0;
  bool collecting = false, hasMaterial = false, failed = false;

  static size_t bytesFor(int w, int h) {
    return 4ull*w*h + 8ull*((w+3)/4)*((h+3)/4);
  }

  bool eligible(int w, int h) const {
    return w>0 && h>0 && uint64_t((w+3)/4)*((h+3)/4)<=pixelLimit &&
           bytesFor(w,h)<=byteLimit;
  }

  void release(bool context) {
    if (context) {
      glDeleteTextures(1,&emission);
      glDeleteTextures(2,small);
      if (fbo) glDeleteFramebuffers(1,&fbo);
      for (auto p : {filter,resolve}) if (p) { locations.erase(p); glDeleteProgram(p); }
    }
    *this = Bloom204{};
  }

  static GLuint image(int w,int h) {
    auto id=texture(GL_RGBA8,w,h,GL_RGBA,GL_UNSIGNED_BYTE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    return id;
  }

  void prepare(int w,int h) {
    if (width==w && height==h && emission) return;
    release(true);
    static const char* filterShader=R"GLSL(#version 300 es
precision highp float;
uniform sampler2D source;
uniform vec2 extent, stepUV;
uniform bool downsample;
out vec4 outColor;
void main(){
  vec2 uv=gl_FragCoord.xy/extent;
  vec3 rgb;
  if(downsample){
    vec2 d=0.25/extent;
    rgb=0.25*(texture(source,uv+d).rgb+texture(source,uv-d).rgb+
              texture(source,uv+vec2(d.x,-d.y)).rgb+texture(source,uv+vec2(-d.x,d.y)).rgb);
  }else{
    // Pairs of adjacent Gaussian weights share a bilinear texture sample.
    vec2 a=stepUV*1.3846154, b=stepUV*3.2307692;
    rgb=texture(source,uv).rgb*0.227027+
        (texture(source,uv+a).rgb+texture(source,uv-a).rgb)*0.3162162+
        (texture(source,uv+b).rgb+texture(source,uv-b).rgb)*0.0702703;
  }
  outColor=vec4(rgb,1.);
}
)GLSL";
    static const char* resolveShader=R"GLSL(#version 300 es
precision highp float;
uniform sampler2D source;
uniform vec2 extent;
)GLSL" STARDROID_WORLD_OUTPUTS204(2) R"GLSL(
void main(){
  vec3 glow=1.-exp(-1.1*texture(source,gl_FragCoord.xy/extent).rgb);
  if(max(max(glow.r,glow.g),glow.b)<0.5/255.)discard;
  // Premultiplied output with zero alpha adds to existing world color.
  color=vec4(glow,0.); owned=vec4(1.,0.,0.,1.);
}
)GLSL";
    filter=program(filterShader); resolve=program(resolveShader);
    filterExtent=glGetUniformLocation(filter,"extent");
    filterMode=glGetUniformLocation(filter,"downsample");
    filterStep=glGetUniformLocation(filter,"stepUV");
    sourceExtent=glGetUniformLocation(resolve,"extent");
    width=w; height=h; lowWidth=(w+3)/4; lowHeight=(h+3)/4;
    emission=image(w,h); small[0]=image(lowWidth,lowHeight); small[1]=image(lowWidth,lowHeight);
    glGenFramebuffers(1,&fbo);
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,small[0],0);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw Error("Bloom framebuffer is incomplete");
    check("bloom allocation");
  }

  void quad(GLuint p,int w,int h) {
    glUseProgram(p);
    glUniform4f(uniform(p,Uniform::rect),0,0,w,h);
    glUniform2f(uniform(p,Uniform::target),w,h);
    glDrawArrays(GL_TRIANGLE_FAN,0,4);
  }

  void blur() {
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glViewport(0,0,lowWidth,lowHeight);
    glDisable(GL_BLEND);
    glActiveTexture(GL_TEXTURE0);
    glBindSampler(0,0);
    glUseProgram(filter);
    glUniform2f(filterExtent,lowWidth,lowHeight);
    for (unsigned i=0;i<3;++i) {
      glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,small[i%2],0);
      glBindTexture(GL_TEXTURE_2D,i?small[(i-1)%2]:emission);
      glUniform1i(filterMode,i==0);
      glUniform2f(filterStep,i==1?1.f/lowWidth:0.f,i==2?1.f/lowHeight:0.f);
      quad(filter,lowWidth,lowHeight);
    }
  }

  void composite() {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,small[0]);
    glUseProgram(resolve);
    glUniform2f(sourceExtent,width,height);
    glEnable(GL_BLEND);
    glBlendEquation(GL_FUNC_ADD);
    glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    quad(resolve,width,height);
    glDisable(GL_BLEND);
  }
};
