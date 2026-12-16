#include "gpu_renderer.h"
#include "gpu_timestamps198.h"
#include "remastered/memory_policy133.h"
#include <GLES3/gl3.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <cmath>
#include <limits>
#include <list>
#include <stdexcept>
#include <string>
#include <unordered_map>

namespace stardroid {
namespace gpu {
namespace {
using namespace remastered::live;
using remastered::Image;
constexpr GLenum contextLost =
    0x0507; // KHR_robustness / ES3.2 error, valid on ES3.0 extensions too.
// Texture row zero is the top of the battlefield, matching the indexed plane.
// The presenter samples v=0 at its top. No readback is used for normal display.
constexpr const char *vertex = R"GLSL(#version 300 es
precision highp float;
uniform vec4 rect; uniform vec2 target;
out vec2 pixel;
void main(){vec2 p=vec2((gl_VertexID==1||gl_VertexID==2)?1.:0.,gl_VertexID>=2?1.:0.);pixel=mix(rect.xy,rect.zw,p);gl_Position=vec4(pixel/target*2.-1.,0.,1.);}
)GLSL";
// Keep world, ownership and emission in one ordered output array. Some Android
// GLES translators silently swap the last two separately named outputs.
#define STARDROID_WORLD_OUTPUTS204(size) "layout(location=0)out vec4 worldOutputs[" #size "];\n" \
    "#define color worldOutputs[0]\n" \
    "#define owned worldOutputs[1]\n" \
    "#define glow204 worldOutputs[2]\n"
constexpr const char *patch_shader = R"GLSL(#version 300 es
precision highp float; precision highp int;
uniform highp usampler2D indices;uniform highp usampler2D dirty;
uniform sampler2D palette;uniform sampler2D coverage;
uniform int density;uniform bool hasCoverage;
)GLSL" STARDROID_WORLD_OUTPUTS204(3) R"GLSL(
void main(){glow204=vec4(0.,0.,0.,1.);ivec2 p=ivec2(gl_FragCoord.xy)/density;uint d=texelFetch(dirty,p,0).r;if(d==0u)discard;if(d==1u&&hasCoverage){ivec2 b=p*density;float own=0.;for(int y=0;y<2;++y)for(int x=0;x<2;++x)if(x<density&&y<density)own+=texelFetch(coverage,b+ivec2(x,y),0).r>.75?1.:0.;if(own>0.)discard;}uint i=texelFetch(indices,p,0).r;color=vec4(texelFetch(palette,ivec2(int(i),0),0).rgb,1.);owned=vec4(0.,0.,0.,1.);}
)GLSL";
// Coherent framebuffer fetch supplies the same destination sample directly on
// tile-based GLES GPUs. Neighbor-sampling effects still use a separate copy.
bool supports_framebuffer_fetch210() {
  GLint count = 0;
  glGetIntegerv(GL_NUM_EXTENSIONS,&count);
  for (GLint i=0; i<count; ++i) {
    const char* name=reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS,i));
    if (name && std::strcmp(name,"GL_EXT_shader_framebuffer_fetch")==0) return true;
  }
  return false;
}
std::string fetch_source210(std::string source) {
  source.insert(source.find('\n')+1,
    "#extension GL_EXT_shader_framebuffer_fetch : require\n#define FETCH_DESTINATION210 1\n");
  return source;
}
constexpr const char *sprite_shader = R"GLSL(#version 300 es
precision highp float;precision highp int;
uniform sampler2D diffuseTex;uniform sampler2D auxiliaryTex;uniform sampler2D brightTex;uniform sampler2D specTex;uniform sampler2D emitTex;
uniform sampler2D warpTex179;uniform vec2 warpOrigin179;uniform sampler2D background;uniform highp usampler2D cells;uniform highp sampler2D lights;uniform highp sampler2D curves;
uniform vec2 sourceOrigin;uniform ivec2 sourceSize;uniform vec3 tint;uniform vec3 solid;uniform bool flipped;uniform bool material;uniform bool lighting;uniform bool terrain;uniform bool shadow;
uniform float sampleScale;uniform int effect;uniform int cloakThreshold;uniform float opacity;uniform ivec2 cellSize;uniform vec2 world;uniform vec3 baseHalf;
#ifdef FETCH_DESTINATION210
layout(location=0)inout vec4 worldOutputs[3];
#define color worldOutputs[0]
#define owned worldOutputs[1]
#define glow204 worldOutputs[2]
#define CURRENT_DESTINATION210 color.rgb
#else
)GLSL" STARDROID_WORLD_OUTPUTS204(3) R"GLSL(
#define CURRENT_DESTINATION210 texelFetch(background,ivec2(gl_FragCoord.xy),0).rgb
#endif
float power16(float p){p=clamp(p,0.,1.);p*=p;p*=p;p*=p;return p*p;}
vec3 byteRound(vec3 p){return floor(clamp(p,0.,255.)+.5);}
void main(){ivec2 dst=ivec2(gl_FragCoord.xy*sampleScale);ivec2 p=dst-ivec2(sourceOrigin);if(flipped)p.x=sourceSize.x-1-p.x;
uvec4 du=uvec4(floor(texelFetch(diffuseTex,p,0)*255.+.5));uvec4 au=uvec4(floor(texelFetch(auxiliaryTex,p,0)*255.+.5));vec4 d=vec4(du);vec4 a=vec4(au);
float alpha=material&&lighting?a.a:d.a;if(alpha<.5)discard;
vec3 rgb=vec3((du.rgb*(65025u-au.r*(255u-uvec3(tint)))+32512u)/65025u);
vec3 emission204=vec3(0.);
if(lighting&&(material||terrain)){
vec3 albedo=rgb;vec3 n=vec3(0.,0.,1.);float ao=1.;float depth=0.;vec3 spec=vec3(0.);
if(material){vec4 b=floor(texelFetch(brightTex,p,0)*255.+.5);vec4 s=floor(texelFetch(specTex,p,0)*255.+.5);vec3 e=floor(texelFetch(emitTex,p,0).rgb*255.+.5);
emission204=e/255.;
vec2 nn=vec2(flipped?255.-a.g:a.g,a.b)/127.5-1.;n=normalize(vec3(nn,sqrt(max(.1,1.-dot(nn,nn)))));
float sun=max(0.,dot(n,normalize(vec3(200.,50.,500.))));ao=b.a/255.;depth=s.a*150./255.;spec=s.rgb;
albedo=b.rgb*(1.-a.r*(255.-tint)/65025.);rgb=(albedo*sun+spec*(sun>0.?power16(dot(n,baseHalf)):0.))*ao+e;
}
bool reflective=material&&any(greaterThan(spec,vec3(0.)));
vec3 view=vec3(0.);bool viewReady=false;
ivec2 cell=clamp(dst/64,ivec2(0),max(cellSize-1,ivec2(0)));
for(int j=0;j<8;++j){uint lid=texelFetch(cells,ivec2(cell.x*8+j,cell.y),0).r;if(lid==0u)break;int id=int(lid)-1;
vec4 pos=texelFetch(lights,ivec2(0,id),0);vec4 lc=texelFetch(lights,ivec2(1,id),0);vec2 delta=vec2(pos.x-float(dst.x),float(dst.y)-pos.y);float sq=dot(delta,delta);if(sq>=pos.z*pos.z)continue;
if(!material){float at=sq*256./(pos.z*pos.z);int q=min(255,int(at));float f=mix(texelFetch(curves,ivec2(q,id),0).r,texelFetch(curves,ivec2(q+1,id),0).r,fract(at));rgb+=albedo*lc.rgb*f;}
else{vec3 dir=normalize(vec3(delta,250.-depth));float dif=max(0.,dot(n,dir));if(dif<=0.)continue;float fall=(1.-sqrt(sq)/pos.z)*lc.a*.9;
float shine=0.;if(reflective){if(!viewReady){view=normalize(vec3(world.x*.5-float(dst.x),float(dst.y)-world.y*.75,1000.-depth));viewReady=true;}shine=power16(dot(n,normalize(dir+view)));}
rgb+=(albedo*dif*lc.rgb+spec*shine)*ao*fall;}
}
rgb=byteRound(rgb);
}
if(shadow){rgb=vec3(0.);alpha=floor((alpha*120.+127.)/255.);}
alpha=floor((alpha*opacity+127.)/255.);
if(effect==5)rgb=solid;
if(effect==6)rgb=vec3(255.);
if(effect==4){ivec2 q=clamp(dst-ivec2(warpOrigin179),ivec2(0),textureSize(warpTex179,0)-1);rgb=floor(texelFetch(warpTex179,q,0).rgb*255.+.5);}
if(effect==2){uvec3 c=uvec3(rgb);uint l=(c.r*77u+c.g*151u+c.b*28u+128u)/256u;rgb=vec3(l*3u/4u,min(255u,l*9u/8u),min(255u,l*265u/100u));}
if(effect==3){float luminance=dot(d.rgb,vec3(77.,151.,28.));
 if(luminance*8.<float(cloakThreshold)*65280.){int shift=int(floor((luminance+4096.)/8192.));ivec2 q=ivec2(clamp(dst.x+shift,0,int(world.x)-1),dst.y);rgb=floor(texelFetch(background,ivec2(vec2(q)/sampleScale),0).rgb*255.+.5);}}
if(alpha<.5)discard;
if(effect==1){vec3 old=floor(CURRENT_DESTINATION210*255.+.5);rgb=min(vec3(255.),old+floor((rgb*alpha+127.)/255.));}
else if(alpha<255.){vec3 old=floor(CURRENT_DESTINATION210*255.+.5);rgb=floor((rgb*alpha+old*(255.-alpha)+127.)/255.);}
glow204=vec4(((effect==0||effect==1)&&!shadow?emission204:vec3(0.))*alpha/255.,effect==1?0.:alpha/255.);
color=vec4(rgb/255.,1.);
owned=vec4(1.,0.,0.,1.);
}
)GLSL";
// The automatic path evaluates the spatial point-light field once per eight HD
// pixels, then interpolates it. Static normal/specular/emissive material detail,
// silhouettes, textures, fog and the game/HUD resolution remain unchanged.
// Three signed half-float RGB fields retain the direction and colour of light;
// alpha on X retains total strength for an approximate point-light reflection.
constexpr const char *light_field_shader163 = R"GLSL(#version 300 es
precision highp float;precision highp int;
uniform highp usampler2D cells;uniform highp sampler2D lights;uniform highp sampler2D curves;
uniform ivec2 cellSize;uniform vec2 world;
layout(location=0)out vec4 fieldX;layout(location=1)out vec4 fieldY;layout(location=2)out vec4 fieldZ;
void main(){vec2 dst=min(floor(gl_FragCoord.xy)*8.,world-1.);ivec2 cell=clamp(ivec2(dst)/64,ivec2(0),max(cellSize-1,ivec2(0)));
vec3 x=vec3(0.),y=vec3(0.),z=vec3(0.);float total=0.;
for(int j=0;j<8;++j){uint lid=texelFetch(cells,ivec2(cell.x*8+j,cell.y),0).r;if(lid==0u)break;int id=int(lid)-1;
vec4 pos=texelFetch(lights,ivec2(0,id),0);vec4 lc=texelFetch(lights,ivec2(1,id),0);vec2 d=vec2(pos.x-dst.x,dst.y-pos.y);float sq=dot(d,d);if(sq>=pos.z*pos.z)continue;
float fall=(1.-sqrt(sq)/pos.z)*lc.a*.9;vec3 dir=normalize(vec3(d,250.));x+=dir.x*lc.rgb*fall;y+=dir.y*lc.rgb*fall;
float at=sq*256./(pos.z*pos.z);int q=min(255,int(at));float flatStrength=mix(texelFetch(curves,ivec2(q,id),0).r,texelFetch(curves,ivec2(q+1,id),0).r,fract(at));z+=lc.rgb*flatStrength;total+=fall;
}
fieldX=vec4(x,total);fieldY=vec4(y,0.);fieldZ=vec4(z,0.);}
)GLSL";
std::string field_sprite_shader163() {
  std::string source(sprite_shader);
  const std::string marker="#ifdef FETCH_DESTINATION210";
  const auto decl=source.find(marker);
  if(decl==std::string::npos)throw Error("Lighting shader declaration is missing");
  source.insert(decl,"uniform highp sampler2D fieldXTex;uniform highp sampler2D fieldYTex;uniform highp sampler2D fieldZTex;uniform vec2 fieldExtent;uniform bool fieldPresent;\n");
  const auto first=source.find("bool reflective=material");
  const auto last=source.find("rgb=byteRound(rgb);",first);
  if(first==std::string::npos||last==std::string::npos)throw Error("Lighting shader block is missing");
  source.replace(first,last-first,R"GLSL(
if(fieldPresent){vec2 uv=(vec2(dst)/8.+.5)/fieldExtent;vec3 fz=texture(fieldZTex,uv).rgb;
if(!material)rgb+=albedo*fz;
else{vec4 fx=texture(fieldXTex,uv);vec3 fy=texture(fieldYTex,uv).rgb;
// A field captures the low-frequency local glow. Detailed normal maps still
// modulate it, while static sunlight and emissive texels above remain exact.
vec3 local=max(fx.rgb*n.x+fy*n.y+fz*n.z,vec3(0.));float shine=0.;
if(any(greaterThan(spec,vec3(0.)))&&fx.a>0.){vec3 dir=normalize(vec3(dot(fx.rgb,vec3(1.)),dot(fy,vec3(1.)),max(.0001,dot(fz,vec3(1.)))));vec3 view=normalize(vec3(world.x*.5-float(dst.x),float(dst.y)-world.y*.75,1000.-depth));shine=power16(dot(n,normalize(dir+view)));}
rgb+=(albedo*local+spec*shine*fx.a)*ao;}
}
)GLSL");
  return source;
}
// Ownership R: 0 = CPU index, 255 = HD color, 128 = exact GPU Classic.
// G retains the exact Classic index (including palette aliases). A partially
// overwritten logical pixel must quantize all physical samples, like sync_indexed.
constexpr const char *exact_index_shader184 = R"GLSL(
uint destinationIndex184(ivec2 q,bool quantize,out bool has,out bool exact){
 ivec2 b=q*density;uint first=uint(floor(texelFetch(coverage,b,0).g*255.+.5));has=false;exact=true;
 for(int y=0;y<2;++y)for(int x=0;x<2;++x)if(x<density&&y<density){uvec2 c=uvec2(floor(texelFetch(coverage,b+ivec2(x,y),0).rg*255.+.5));has=has||c.r!=0u;exact=exact&&c.r==128u&&c.g==first;}
 if(exact)return first;if(!has)return texelFetch(indices,q,0).r;if(!quantize)return 0u;
 uvec3 sum=uvec3(0u);for(int y=0;y<2;++y)for(int x=0;x<2;++x)if(x<density&&y<density)sum+=uvec3(floor(texelFetch(background,b+ivec2(x,y),0).rgb*255.+.5));
 uint n=uint(density*density);uvec3 rgb=((sum+n/2u)/n)>>3;uint key=rgb.r*1024u+rgb.g*32u+rgb.b;return texelFetch(nearest,ivec2(int(key&255u),int(key>>8)),0).r;
}
)GLSL";
const std::string fog_shader = std::string(R"GLSL(#version 300 es
precision highp float;precision highp int;
uniform sampler2D background;uniform sampler2D coverage;uniform sampler2D palette;uniform highp usampler2D levels;uniform highp usampler2D indices;uniform highp usampler2D dark;uniform highp usampler2D nearest;uniform int density;
)GLSL" STARDROID_WORLD_OUTPUTS204(2) R"GLSL(
)GLSL")+exact_index_shader184+R"GLSL(
void main(){ivec2 p=ivec2(gl_FragCoord.xy);ivec2 q=p/density;uint l=texelFetch(levels,q,0).r;bool has,exact;uint i=destinationIndex184(q,l==0u,has,exact);
 owned=vec4(has&&!exact&&l>0u?1.:0.,0.,0.,1.);
 if(has&&!exact&&l>0u){vec3 rgb=floor(texelFetch(background,p,0).rgb*255.+.5);color=vec4(floor((rgb*float(l)+15.)/31.)/255.,1.);}
 else{uint k=texelFetch(dark,ivec2(int(i),int(l)),0).r;color=vec4(texelFetch(palette,ivec2(int(k),0),0).rgb,1.);if(exact)owned=vec4(128./255.,float(k)/255.,0.,1.);}}
)GLSL";
std::string fog_grid_shader165() {
  std::string source(fog_shader);
  const auto marker=source.find(STARDROID_WORLD_OUTPUTS204(2));
  if(marker==std::string::npos)throw Error("Fog grid shader declaration is missing");
  source.insert(marker,R"GLSL(
uniform ivec4 fogOrigin165;
int fogFloor165(int v){return v>=0?v/32:-((-v+31)/32);}
uint fogLevel165(ivec2 q){
 ivec2 m=fogOrigin165.xy+q-16;
 ivec2 t=ivec2(fogFloor165(m.x),fogFloor165(m.y)),f=m-t*32;
 ivec2 g=clamp(t-fogOrigin165.zw,ivec2(0),textureSize(levels,0)-2);
 uint a=texelFetch(levels,g,0).r*uint(32-f.x)+texelFetch(levels,g+ivec2(1,0),0).r*uint(f.x);
 uint b=texelFetch(levels,g+ivec2(0,1),0).r*uint(32-f.x)+texelFetch(levels,g+ivec2(1,1),0).r*uint(f.x);
 return (a*uint(32-f.y)+b*uint(f.y))>>10;
}
)GLSL");
  const std::string old="uint l=texelFetch(levels,q,0).r;";
  const auto at=source.find(old);if(at==std::string::npos)throw Error("Fog grid shader sampling block is missing");
  source.replace(at,old.size(),"uint l=fogLevel165(q);");
  return source;
}
// Evaluate the existing CPU water formula at the actual output samples. Static
// diffuse/masks and the shared animated normal frames stay in the bounded cache.
// This removes 4096 CPU iterations and two transient uploads per visible tile.
std::string water_sprite_shader164(bool field) {
  std::string source=field?field_sprite_shader163():std::string(sprite_shader);
  const auto marker=source.find(STARDROID_WORLD_OUTPUTS204(3));
  if(marker==std::string::npos)throw Error("Water shader declaration is missing");
  source.insert(marker,R"GLSL(
uniform highp sampler2D waterLast164;
uniform vec2 waterOrigin164;uniform vec3 waterFrame164;
vec4 waterSample164(sampler2D image,vec2 pos,bool repeatImage){
 ivec2 size=textureSize(image,0);vec2 at=repeatImage?fract(pos)*vec2(size)-.5:clamp(pos,vec2(0.),vec2(size-1));
 ivec2 corner=ivec2(floor(at));vec2 f=at-vec2(corner);vec4 value=vec4(0.);
 for(int y=0;y<2;++y)for(int x=0;x<2;++x){ivec2 q=corner+ivec2(x,y);q=repeatImage?(q+size)%size:min(q,size-1);
 float weight=(x!=0?f.x:1.-f.x)*(y!=0?f.y:1.-f.y);value+=floor(texelFetch(image,q,0)*255.+.5)*weight;}
 return value;
}
vec3 waterField164(sampler2D first,sampler2D second,vec2 uv){vec3 a=waterSample164(first,uv,true).rgb,b=waterSample164(second,uv,true).rgb;return (a+(b-a)*waterFrame164.y)/127.5-1.;}
uvec4 waterDiffuse164(ivec2 p){
 vec4 src=floor(texelFetch(diffuseTex,p,0)*255.+.5);float amount=floor(texelFetch(auxiliaryTex,p,0).r*255.+.5)/255.;if(amount==0.)return uvec4(src);
 float time=waterFrame164.x;vec2 wp=waterOrigin164+vec2(p);
 vec3 n1=waterField164(brightTex,specTex,vec2(wp.x/256.-time/40.,wp.y/256.-time/20.));
 vec3 n2=waterField164(emitTex,waterLast164,vec2(wp.x/64.-time/10.,wp.y/64.-time*.09));
 vec3 n=vec3((n1.xy+n2.xy*.6)*.6,n1.z);float len=sqrt(dot(n,n));if(len>0.)n/=len;
 vec2 displaced=vec2(p)+n.xy*vec2(1.216,1.856);
 vec2 uv=2.*(sourceOrigin+vec2(p))/max(world,vec2(1.))-1.;
 float dx=max(0.,1.-abs(uv.x-waterFrame164.z)),dy=max(0.,1.-abs(uv.y+.2));
 float spec=(n.x*1.2+n.y+n.z)*.2*dx*dx*dx*dy*255.;
 float distortion=min(amount,waterSample164(auxiliaryTex,displaced,false).r/255.);
 vec3 shifted=waterSample164(diffuseTex,displaced,false).rgb;
 vec3 value=src.rgb+(shifted-src.rgb)*distortion*distortion+spec*(amount*(1.-distortion)+distortion);
 return uvec4(uvec3(clamp(value,0.,255.)),uint(src.a));
}
)GLSL");
  const std::string old="uvec4 du=uvec4(floor(texelFetch(diffuseTex,p,0)*255.+.5));uvec4 au=uvec4(floor(texelFetch(auxiliaryTex,p,0)*255.+.5));";
  const auto at=source.find(old);if(at==std::string::npos)throw Error("Water diffuse shader block is missing");
  source.replace(at,old.size(),"uvec4 du=waterDiffuse164(p);uvec4 au=uvec4(0u,128u,128u,du.a);");
  return source;
}
// Keep the validated water program unchanged. Heat reuses its bounded image
// sampling helpers, replacing only the distinct Ashworld displacement formula.
std::string heat_sprite_shader165(bool field) {
  std::string source=water_sprite_shader164(field);
  const auto first=source.find(" vec3 n1=waterField164(");
  const auto last=source.find(" return uvec4(uvec3(clamp(value,0.,255.)),uint(src.a));",first);
  if(first==std::string::npos||last==std::string::npos)throw Error("Heat shader block is missing");
  source.replace(first,last-first,R"GLSL(
 vec4 noise=waterSample164(brightTex,vec2(wp.x/256.+cos(time/10.)*.3,wp.y/256.+time/10.),true);
 vec2 displaced=vec2(p)+vec2(cos(noise.r/255.*3.14+time*.5)*1.9,sin(noise.g/255.*3.14+time*.5)*.5);
 float distortion=min(amount,waterSample164(auxiliaryTex,displaced,false).r/255.);
 vec3 shifted=waterSample164(diffuseTex,displaced,false).rgb;
 // Match TerrainWater::apply at fractional mask boundaries.
 distortion*=clamp(shifted.r-51.,0.,1.)*min(shifted.r*2.4/255.,1.);
 vec3 value=src.rgb+(shifted-src.rgb)*distortion;
)GLSL");
  return source;
}
std::string foliage_sprite_shader165(bool field) {
  std::string source=field?field_sprite_shader163():std::string(sprite_shader);
  const auto marker=source.find(STARDROID_WORLD_OUTPUTS204(3));
  if(marker==std::string::npos)throw Error("Foliage shader declaration is missing");
  source.insert(marker,R"GLSL(
uniform ivec4 foliageCrop165;uniform ivec4 foliageLayout165;
uniform highp uvec4 foliageMap165[58];
uint foliageWord165(int i){return foliageMap165[i/4][i%4];}
)GLSL");
  const std::string old="uvec4 du=uvec4(floor(texelFetch(diffuseTex,p,0)*255.+.5));uvec4 au=uvec4(floor(texelFetch(auxiliaryTex,p,0)*255.+.5));";
  const auto at=source.find(old);if(at==std::string::npos)throw Error("Foliage diffuse shader block is missing");
  source.replace(at,old.size(),R"GLSL(
// Packed one-dimensional CPU maps preserve exact C++ division/round ties on
// every GLES3 driver. The GPU still does all pixel expansion and atlas sampling.
int shift=int((foliageWord165(foliageLayout165.z+p.y/10)>>(uint(p.y%10)*3u))&7u)-2;
int x=p.x-2-shift;if(x<0||x>=foliageLayout165.x)discard;
uint tx=(foliageWord165(x/4)>>(uint(x%4)*8u))&255u;
uint ty=(foliageWord165(foliageLayout165.y+p.y/4)>>(uint(p.y%4)*8u))&255u;
ivec2 q=foliageCrop165.xy+ivec2(tx,ty);
uvec4 du=uvec4(floor(texelFetch(diffuseTex,q,0)*255.+.5));uvec4 au=uvec4(floor(texelFetch(auxiliaryTex,q,0)*255.+.5));
)GLSL");
  return source;
}
constexpr const char *star_vertex162 = R"GLSL(#version 300 es
precision highp float;
layout(location=0)in vec2 position;layout(location=1)in vec2 uv;
uniform vec2 target;flat out vec2 source;
void main(){source=uv;gl_Position=vec4(position/target*2.-1.,0.,1.);}
)GLSL";
constexpr const char *star_shader162 = R"GLSL(#version 300 es
precision highp float;precision highp int;
uniform sampler2D diffuseTex;uniform sampler2D background;uniform float sampleScale;flat in vec2 source;
)GLSL" STARDROID_WORLD_OUTPUTS204(3) R"GLSL(
void main(){glow204=vec4(0.,0.,0.,1.);uvec4 d=uvec4(floor(texelFetch(diffuseTex,ivec2(gl_FragCoord.xy*sampleScale)+ivec2(source),0)*255.+.5));if(d.a==0u)discard;
uvec3 rgb=d.rgb;if(d.a<255u){uvec3 old=uvec3(floor(texelFetch(background,ivec2(gl_FragCoord.xy),0).rgb*255.+.5));rgb=(rgb*d.a+old*(255u-d.a)+127u)/255u;}
color=vec4(vec3(rgb)/255.,1.);owned=vec4(1.,0.,0.,1.);}
)GLSL";
constexpr const char *solid_shader = R"GLSL(#version 300 es
precision highp float;uniform vec4 value;)GLSL" STARDROID_WORLD_OUTPUTS204(3) R"GLSL(void main(){glow204=vec4(0.,0.,0.,1.);color=value;owned=vec4(1.,0.,0.,1.);}
)GLSL";
enum class Uniform {
  rect,
  target,
  indices,
  dirty,
  palette,
  coverage,
  density,
  diffuseTex,
  auxiliaryTex,
  brightTex,
  specTex,
  emitTex,
  background,
  cells,
  lights,
  curves,
  sourceOrigin,
  sourceSize,
  tint,
  solid,
  flipped,
  material,
  lighting,
  terrain,
  shadow,
  effect,
  cloakThreshold,
  opacity,
  cellSize,
  world,
  baseHalf,
  levels,
  dark,
  nearest,
  value,
  sampleScale,
  hasCoverage,
  fieldXTex, fieldYTex, fieldZTex, fieldExtent, fieldPresent,
  waterLast164,waterOrigin164,waterFrame164,
  foliageCrop165,foliageLayout165,foliageMap165,
  fogOrigin165, warpTex179, warpOrigin179,
  Count
};
using Locations = std::array<GLint, size_t(Uniform::Count)>;
std::unordered_map<GLuint, Locations> locations;
GLint uniform(GLuint p, Uniform u) { return locations.at(p)[size_t(u)]; }
GLuint compile(GLenum kind, const char *source) {
  GLuint s = glCreateShader(kind);
  glShaderSource(s, 1, &source, nullptr);
  glCompileShader(s);
  GLint ok = 0;
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[2048] = {};
    glGetShaderInfoLog(s, sizeof(log), nullptr, log);
    glDeleteShader(s);
    throw Error(std::string("GPU shader: ") + log);
  }
  return s;
}
GLuint program(const char *fragment,const char *vertexSource=vertex,bool fieldSprite=false,bool waterSprite=false,bool foliageSprite=false,bool gridFog=false,bool spriteSamplers=false) {
  GLuint v = compile(GL_VERTEX_SHADER, vertexSource), f = 0, p = 0;
  try {
    f = compile(GL_FRAGMENT_SHADER, fragment);
    p = glCreateProgram();
  } catch (...) {
    glDeleteShader(v);
    if (f)
      glDeleteShader(f);
    throw;
  }
  glAttachShader(p, v);
  glAttachShader(p, f);
  glLinkProgram(p);
  glDeleteShader(v);
  glDeleteShader(f);
  GLint ok = 0;
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) {
    char log[2048] = {};
    glGetProgramInfoLog(p, sizeof(log), nullptr, log);
    glDeleteProgram(p);
    throw Error(std::string("GPU program: ") + log);
  }
  const char *names[] = {
      "rect",     "target",       "indices",    "dirty",        "palette",
      "coverage", "density",      "diffuseTex", "auxiliaryTex", "brightTex",
      "specTex",  "emitTex",      "background", "cells",        "lights",
      "curves",   "sourceOrigin", "sourceSize", "tint",         "solid",
      "flipped",  "material",     "lighting",   "terrain",      "shadow",
      "effect",   "cloakThreshold",        "opacity",    "cellSize",     "world",
      "baseHalf", "levels",       "dark",       "nearest",      "value", "sampleScale", "hasCoverage", "fieldXTex", "fieldYTex", "fieldZTex", "fieldExtent", "fieldPresent", "waterLast164", "waterOrigin164", "waterFrame164", "foliageCrop165", "foliageLayout165", "foliageMap165[0]", "fogOrigin165", "warpTex179", "warpOrigin179"};
  Locations loc{};
  for (size_t i = 0; i < loc.size(); ++i)
    loc[i] = glGetUniformLocation(p, names[i]);
  try {
    locations[p] = loc;
  } catch (...) {
    glDeleteProgram(p);
    throw;
  }
  glUseProgram(p);
  const auto set = [&](Uniform u, int unit) {
    if (uniform(p, u) >= 0)
      glUniform1i(uniform(p, u), unit);
  };
  if (fragment == patch_shader) {
    set(Uniform::indices, 0);
    set(Uniform::dirty, 1);
    set(Uniform::palette, 2);
    set(Uniform::coverage, 3);
  } else if (fragment == sprite_shader || fieldSprite || waterSprite || foliageSprite || spriteSamplers) {
    set(Uniform::diffuseTex, 0);
    set(Uniform::auxiliaryTex, 1);
    set(Uniform::brightTex, 2);
    set(Uniform::specTex, 3);
    set(Uniform::emitTex, 4);
    set(Uniform::background, 5);
    set(Uniform::cells, 6);
    set(Uniform::lights, 7);
    set(Uniform::curves, 8);
    set(Uniform::warpTex179, 13);
    if(fieldSprite){set(Uniform::fieldXTex,9);set(Uniform::fieldYTex,10);set(Uniform::fieldZTex,11);}
    if(waterSprite)set(Uniform::waterLast164,12);
  } else if(fragment==light_field_shader163){
    set(Uniform::cells,6);set(Uniform::lights,7);set(Uniform::curves,8);
  } else if (fragment == star_shader162) {
    set(Uniform::diffuseTex, 0);set(Uniform::background, 5);
  } else if (fragment == fog_shader.c_str() || gridFog) {
    set(Uniform::background, 0);
    set(Uniform::coverage, 1);
    set(Uniform::palette, 2);
    set(Uniform::levels, 3);
    set(Uniform::indices, 4);
    set(Uniform::dark, 5);
    set(Uniform::nearest, 6);
  }
  return p;
}
void bindTexture(GLuint, Uniform, unsigned unit, GLuint texture) {
  glActiveTexture(GL_TEXTURE0 + unit);
  glBindTexture(GL_TEXTURE_2D, texture);
}
GLuint texture(GLint internal, int w, int h, GLenum format, GLenum type,
               const void *bytes = nullptr) {
  GLuint id = 0;
  glGenTextures(1, &id);
  glBindTexture(GL_TEXTURE_2D, id);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, internal, w, h, 0, format, type, bytes);
  return id;
}
void check(const char *operation) {
  GLenum err = glGetError();
  if (err == contextLost)
    throw ContextLost("GPU context was lost.");
  if (err != GL_NO_ERROR)
    throw Error(std::string("GPU ") + operation + " failed (" +
                std::to_string(unsigned(err)) + ")");
}

struct CachedPose {
  std::array<GLuint, 5> tex{};
  size_t bytes = 0;
  std::list<uint64_t>::iterator recent;
  bool material = false, partialAlpha = false, hasEmission204 = false;
  int width = 0, height = 0, stride = 0;
};
#include "classic_gpu_backend169.h"
#include "classic_shadow184.h"
#include "remastered/bloom204.h"
#undef STARDROID_WORLD_OUTPUTS204
class Renderer final : public SceneSink {
  ClassicGpu169 classic169;
  ClassicShadow184 shadow184;
  Bloom204 bloom;
  bool bloomRequested=false;
  GLuint attachedEmission204=0;
  GLuint fbo = 0, color = 0, owned = 0, ownedRead = 0, snapshot = 0,
         indexTex = 0, dirtyTex = 0, paletteTex = 0, levelTex = 0, darkTex = 0,
         nearestTex = 0;
  GLuint lightsTex = 0, cellsTex = 0, curvesTex = 0, vao = 0, patchProgram = 0,
         spriteProgram = 0, fetchSprite210 = 0, fogProgram = 0, solidProgram = 0;
  GLuint waterProgram164=0,waterFieldProgram164=0;
  GLuint heatProgram165=0,heatFieldProgram165=0,foliageProgram165=0,foliageFieldProgram165=0;
  bool waterUnavailable164=false;
  bool heatUnavailable165=false,foliageUnavailable165=false;
  const WaterSurface164* activeWater164=nullptr;
  const FoliageSurface165* activeFoliage165=nullptr;
  const FogGrid165* activeFogGrid165=nullptr;
  GLuint fogGridProgram165=0,fogGridTex165=0;
  int fogGridWidth165=0,fogGridHeight165=0;
  bool fogGridUnavailable165=false,fogLevelsInitialized165=false;
  std::vector<uint8_t> fogGridBytes165;
  std::array<GLuint,5> waterTextures164{};
  GLuint starProgram162=0,starVao162=0,starBuffer162=0;
  bool test162=false,allocatedHd=false,lowDensity162=false;
  bool lightingTest163=false,fieldUnavailable163=false,fieldBudgetExceeded163=false;
  bool starUnavailable166=false,waterFieldUnavailable166=false;
  bool heatFieldUnavailable166=false,foliageFieldUnavailable166=false;
  GLuint fieldFbo163=0,fieldProgram163=0,fieldSpriteProgram163=0,fetchFieldSprite210=0;
  std::array<GLuint,3> fieldTex163{};
  int fieldWidth163=0,fieldHeight163=0;
  uint64_t lightRevision163=1,fieldRevision163=0;
  int fieldWorldWidth163=0,fieldWorldHeight163=0;
  bool fieldUsedFrame163=false;
  float zoom162=1.f;
  std::array<uint8_t,1024> paletteBytes162{};
  std::array<uint8_t,8192> darkBytes162{};
  bool paletteUploaded162=false,darkUploaded162=false;
  std::vector<float> starVertices162;
  int w = 0, h = 0, visible = 0, density = 1,textureLimit162=0;
  size_t pitch = 0;
  uint8_t *indexed = nullptr;
  const uint8_t *palette = nullptr;
  bool frameGood = false, inFog = false, hdMode = false;
  std::vector<uint8_t> dirty, levels, readback, readbackOwned, packBytes;
  int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
  std::unordered_map<uint64_t, CachedPose> cache;
  std::list<uint64_t> cacheOrder;
  CachedPose transient;
  size_t cacheBytes = 0;
  const LightingFrame *uploadedLighting = nullptr;
  std::unique_ptr<Palette> hdQuantizer;
  size_t cellsBytes = 0;
  int lightCellColumns = 0, lightCellRows = 0;
  // Retain only active rows; avoid rebuilding and sending the 512-light
  // capacity on every frame. Stale texture rows cannot be referenced by cells.
  std::vector<float> lightRows, curveRows;
  std::vector<uint16_t> cellRows;
  Statistics counts;
  unsigned spriteUploads198 = 0;
  uint64_t spriteUploadNs198 = 0;
  std::array<uint64_t, 2> admitted198{};
  static constexpr size_t cacheEntries = 4096;
  static size_t cacheLimit() {
    return memory_limits133(memory_profile133()).gpu_bytes;
  }
  bool prepareWaterProgram164() {
    if(waterUnavailable164)return false;
    try {
      if(!waterProgram164) {
        const auto source=water_sprite_shader164(false);
        waterProgram164=program(source.c_str(),vertex,false,true);
      }
      return true;
    }catch(const ContextLost&){throw;}
    catch(const Error&){waterUnavailable164=true;return false;}
  }
  bool prepareHeatProgram165() {
    if(heatUnavailable165)return false;
    try {
      if(!heatProgram165){const auto source=heat_sprite_shader165(false);heatProgram165=program(source.c_str(),vertex,false,true);}
      return true;
    }catch(const ContextLost&){throw;}
    catch(const Error&){heatUnavailable165=true;return false;}
  }
  bool prepareFoliageProgram165() {
    if(foliageUnavailable165)return false;
    try {
      if(!foliageProgram165){const auto source=foliage_sprite_shader165(false);foliageProgram165=program(source.c_str(),vertex,false,false,true);}
      return true;
    }catch(const ContextLost&){throw;}
    catch(const Error&){foliageUnavailable165=true;return false;}
  }
  void restoreOptionalTarget166() {
    // Capability probes may leave an error or a different target bound. They
    // never justify hiding context loss or retrying a partially drawn frame.
    for(unsigned n=0;n<16;++n){const auto error=glGetError();
      if(error==contextLost)throw ContextLost("GPU context was lost.");
      if(error==GL_NO_ERROR)break;
    }
    glUseProgram(spriteProgram);glBindBuffer(GL_ARRAY_BUFFER,0);target();
  }
  bool effectFieldAvailable166() const {
    if(activeWater164)return !(activeWater164->heat165?heatFieldUnavailable166:waterFieldUnavailable166);
    return !activeFoliage165||!foliageFieldUnavailable166;
  }
  bool prepareEffectField166() {
    GLuint* selected=nullptr;bool* unavailable=nullptr;
    if(activeWater164){
      selected=activeWater164->heat165?&heatFieldProgram165:&waterFieldProgram164;
      unavailable=activeWater164->heat165?&heatFieldUnavailable166:&waterFieldUnavailable166;
    }else if(activeFoliage165){selected=&foliageFieldProgram165;unavailable=&foliageFieldUnavailable166;}
    else return true;
    if(*unavailable)return false;
    if(*selected)return true;
    try {
      const auto source=activeFoliage165?foliage_sprite_shader165(true):
          activeWater164->heat165?heat_sprite_shader165(true):water_sprite_shader164(true);
      *selected=program(source.c_str(),vertex,true,activeWater164!=nullptr,activeFoliage165!=nullptr);
      check("optional effect lighting program166");return true;
    }catch(const ContextLost&){throw;}
    catch(const Error&){
      // Keep the already working direct GPU effect. Only this optional field
      // variant failed; a CPU water/heat/foliage fallback would waste that path.
      *unavailable=true;
      glUseProgram(spriteProgram);
      if(*selected){locations.erase(*selected);glDeleteProgram(*selected);*selected=0;}
      restoreOptionalTarget166();return false;
    }
  }
  bool prepareStars166() {
    if(starUnavailable166)return false;
    if(starProgram162)return true;
    try {
      starProgram162=program(star_shader162,star_vertex162);
      glGenVertexArrays(1,&starVao162);glGenBuffers(1,&starBuffer162);
      glBindVertexArray(starVao162);glBindBuffer(GL_ARRAY_BUFFER,starBuffer162);
      glEnableVertexAttribArray(0);glEnableVertexAttribArray(1);
      glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,4*sizeof(float),nullptr);
      glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,4*sizeof(float),reinterpret_cast<void*>(2*sizeof(float)));
      check("optional star batch program166");glBindBuffer(GL_ARRAY_BUFFER,0);target();return true;
    }catch(const ContextLost&){throw;}
    catch(const Error&){
      starUnavailable166=true;glUseProgram(spriteProgram);
      if(starProgram162){locations.erase(starProgram162);glDeleteProgram(starProgram162);starProgram162=0;}
      if(starVao162)glDeleteVertexArrays(1,&starVao162);
      if(starBuffer162)glDeleteBuffers(1,&starBuffer162);
      starVao162=starBuffer162=0;restoreOptionalTarget166();return false;
    }
  }
  GLuint uploadWaterImage164(const Image& image,uint64_t identity) {
    auto found=cache.find(identity);
    if(found!=cache.end()) {
      cacheOrder.splice(cacheOrder.begin(),cacheOrder,found->second.recent);
      return found->second.tex[0];
    }
    const size_t bytes=image.rgba.size();
    while((cacheBytes+transient.bytes+bytes>cacheLimit()||cache.size()>=cacheEntries)&&!cache.empty())evictOldest();
    CachedPose fresh;fresh.width=image.width;fresh.height=image.height;fresh.stride=image.width;fresh.bytes=bytes;
    fresh.tex[0]=texture(GL_RGBA8,image.width,image.height,GL_RGBA,GL_UNSIGNED_BYTE,image.rgba.data());
    try {
      check("water image upload");cacheOrder.push_front(identity);fresh.recent=cacheOrder.begin();
      try{cache.emplace(identity,fresh);}catch(...){cacheOrder.pop_front();throw;}
    }catch(...){deletePose(fresh);throw;}
    cacheBytes+=bytes;++counts.uploads;counts.uploaded_bytes+=bytes;
    ++counts.water_image_uploads;counts.water_image_uploaded_bytes+=bytes;
    return fresh.tex[0];
  }
  void evictOldest() {
    // Constant-time LRU eviction: scanning thousands of cached poses on each
    // animation cache miss makes busy scenes slower as the cache fills.
    auto oldest = cache.find(cacheOrder.back());
    cacheOrder.pop_back();
    cacheBytes -= oldest->second.bytes;
    deletePose(oldest->second);
    cache.erase(oldest);
  }
  void enforceCacheLimit() {
    if (cacheBytes + transient.bytes <= cacheLimit())
      return;
    deletePose(transient);
    while (cacheBytes > cacheLimit() && !cache.empty())
      evictOldest();
  }
  void deletePose(CachedPose &p) {
    glDeleteTextures(5, p.tex.data());
    p = CachedPose{};
  }
  void target(bool coverage = true) {
    coverage = coverage && owned != 0;
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D,
                           coverage ? owned : 0, 0);
    const GLuint emission=bloom.collecting ? bloom.emission : 0;
    if(attachedEmission204!=emission) {
      glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT2,GL_TEXTURE_2D,emission,0);
      attachedEmission204=emission;
    }
    const GLenum buffers[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
    glDrawBuffers(bloom.collecting ? 3 : coverage ? 2 : 1, buffers);
    glViewport(0, 0, w * density, visible * density);
    glBindVertexArray(vao);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
  }
  void quad(GLuint p, float left, float top, float right, float bottom) {
    glUseProgram(p);
    glUniform4f(uniform(p, Uniform::rect), left, top, right, bottom);
    glUniform2f(uniform(p, Uniform::target), w * density, visible * density);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    ++counts.draws;
  }
  void clearDirty() {
    x0 = w;
    y0 = visible;
    x1 = y1 = 0;
  }
  void mark(size_t offset, size_t count, uint8_t kind) {
    if (!indexed || !count || inFog)
      return;
    const size_t extent = pitch * size_t(visible);
    if (offset >= extent)
      return;
    size_t end = offset + std::min(count, extent - offset);
    while (offset < end) {
      int y = int(offset / pitch), x = int(offset % pitch);
      size_t n = std::min(end - offset, pitch - size_t(x));
      if (x < w) {
        int last = std::min(w, x + int(n));
        auto *p = dirty.data() + size_t(y) * w + x;
        for (int xx = x; xx < last; ++xx, ++p)
          *p = std::max(*p, kind);
        x0 = std::min(x0, x);
        x1 = std::max(x1, last);
        y0 = std::min(y0, y);
        y1 = std::max(y1, y + 1);
      }
      offset += n;
    }
  }
  void update(GLuint tex, GLenum format, GLenum type, int width, int height,
              const void *data) {
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, format, type, data);
    ++counts.uploads;
    counts.uploaded_bytes +=
        size_t(width) * height * (format == GL_RGBA ? 4u : 1u) *
        (type == GL_FLOAT ? 4u : (type == GL_UNSIGNED_SHORT ? 2u : 1u));
  }
  void copyBackground(int left, int top, int right, int bottom) {
    left = std::max(0, left);
    top = std::max(0, top);
    right = std::min(w * density, right);
    bottom = std::min(visible * density, bottom);
    if (left >= right || top >= bottom)
      return;
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glBindTexture(GL_TEXTURE_2D, snapshot);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, left, top, left, top, right - left,
                        bottom - top);
    ++counts.copies;counts.copied_pixels+=uint64_t(right-left)*(bottom-top);
  }
  void allocate(int width, int height, int shown, int scale) {
    if (width == w && height == h && shown == visible && scale == density &&
        fbo && allocatedHd==hdMode)
      return;
    GLuint textures[] = {color,    owned,    ownedRead, snapshot,
                         indexTex, dirtyTex, levelTex};
    glDeleteTextures(7, textures);
    if (fbo)
      glDeleteFramebuffers(1, &fbo);
    fbo = 0;
    attachedEmission204=0;
    color = owned = ownedRead = snapshot = indexTex = dirtyTex = levelTex = 0;
    w = width;
    h = height;
    visible = shown;
    density = scale;
    allocatedHd=hdMode;
    GLint limit = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &limit);textureLimit162=limit;
    if (w * density > limit || visible * density > limit ||
        uint64_t(w) * visible * density * density > 16u * 1024u * 1024u)
      throw Error("GPU battlefield exceeds device texture limit");
    color = texture(GL_RGBA8, w * density, visible * density, GL_RGBA,
                    GL_UNSIGNED_BYTE);
    if (hdMode) {
      owned = texture(GL_RG8, w * density, visible * density, GL_RG,
                      GL_UNSIGNED_BYTE);
      ownedRead = texture(GL_RG8, w * density, visible * density, GL_RG,
                          GL_UNSIGNED_BYTE);
      snapshot = texture(GL_RGBA8, w * density, visible * density, GL_RGBA,
                         GL_UNSIGNED_BYTE);
    }
    indexTex = texture(GL_R8UI, w, visible, GL_RED_INTEGER, GL_UNSIGNED_BYTE);
    dirtyTex = texture(GL_R8UI, w, visible, GL_RED_INTEGER, GL_UNSIGNED_BYTE);
    if (hdMode)
      levelTex = texture(GL_R8UI, w, visible, GL_RED_INTEGER, GL_UNSIGNED_BYTE);
    glGenFramebuffers(1, &fbo);
    target();
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           color, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
      throw Error("GPU framebuffer is incomplete");
    dirty.resize(size_t(w) * visible);
    if (hdMode)
      levels.resize(size_t(w) * visible);
    check("allocation");
  }
  void init(bool hd) {
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    if (!patchProgram) {
      patchProgram = program(patch_shader);
      solidProgram = program(solid_shader);
      glGenVertexArrays(1, &vao);
      paletteTex = texture(GL_RGBA8, 256, 1, GL_RGBA, GL_UNSIGNED_BYTE);
    }
    if (hd && !spriteProgram) {
      spriteProgram = program(sprite_shader);
      if (supports_framebuffer_fetch210()) {
        try {
          auto source=fetch_source210(sprite_shader);
          fetchSprite210=program(source.c_str(),vertex,false,false,false,false,true);
        } catch (const Error&) {
          // GLSL support for the active render targets also varies by driver.
          fetchSprite210=0;
        }
      }
      fogProgram = program(fog_shader.c_str());
      darkTex = texture(GL_R8UI, 256, 32, GL_RED_INTEGER, GL_UNSIGNED_BYTE);
      nearestTex = texture(GL_R8UI, 256, 128, GL_RED_INTEGER, GL_UNSIGNED_BYTE);
      lightsTex = texture(GL_RGBA32F, 2, 512, GL_RGBA, GL_FLOAT);
      curvesTex = texture(GL_R32F, 257, 512, GL_RED, GL_FLOAT);
      cellsTex = texture(GL_R16UI, 8, 1, GL_RED_INTEGER, GL_UNSIGNED_SHORT);
      cellsBytes = 16;
      hdQuantizer = std::make_unique<Palette>();
    }
    check("initialization");
  }
  CachedPose &upload(const Pose &pose) {
    if (pose.gpu_identity) {
      auto f = cache.find(pose.gpu_identity);
      if (f != cache.end()) {
        if (f->second.width == pose.width && f->second.height == pose.height &&
            f->second.stride == pose.stride) {
          cacheOrder.splice(cacheOrder.begin(), cacheOrder, f->second.recent);
          return f->second;
        }
        cacheOrder.erase(f->second.recent);
        cacheBytes -= f->second.bytes;
        deletePose(f->second);
        cache.erase(f);
      }
    }
    const bool charge = pose.gpu_identity && (pose.gpu_identity == admitted198[0] || pose.gpu_identity == admitted198[1]);
    const auto started = charge ? native_diagnostics159::clock_ns() : 0;
    const size_t n = size_t(pose.width) * pose.height;
    const size_t bytes = n * (pose.material ? 20u : 8u);
    if (n > 4u * 1024u * 1024u || bytes > cacheLimit())
      throw Error("GPU sprite exceeds texture budget");
    const bool reuse =
        !pose.gpu_identity && transient.width == pose.width &&
        transient.height == pose.height && transient.stride == pose.stride &&
        transient.material == (pose.material != nullptr) && transient.tex[0];
    if (!reuse)
      deletePose(transient);
    while (
        (cacheBytes + bytes > cacheLimit() || cache.size() >= cacheEntries) &&
        !cache.empty()) {
      evictOldest();
    }
    CachedPose fresh;
    struct Guard {
      CachedPose &p;
      bool active = true;
      ~Guard() {
        if (active)
          glDeleteTextures(5, p.tex.data());
      }
    } guard{fresh, !reuse};
    if (reuse)
      fresh = transient;
    fresh.partialAlpha = false;
    fresh.hasEmission204=false;
    fresh.bytes = bytes;
    fresh.width = pose.width;
    fresh.height = pose.height;
    fresh.stride = pose.stride;
    fresh.material = pose.material != nullptr;
    packBytes.resize(n * (fresh.material ? 20u : 8u));
    for (int y = 0; y < pose.height; ++y)
      for (int x = 0; x < pose.width; ++x) {
        size_t i = size_t(y) * pose.width + x, at = size_t(y) * pose.stride + x;
        const auto &p = pose.first[at];
        if (p.a > 0 && p.a < 255)
          fresh.partialAlpha = true;
        auto *d = packBytes.data() + i * 4;
        d[0] = p.r;
        d[1] = p.g;
        d[2] = p.b;
        d[3] = p.a;
        auto *a = packBytes.data() + n * 4 + i * 4;
        a[0] = p.team;
        a[1] = a[2] = 128;
        a[3] = p.a;
        if (pose.material) {
          const auto &m = pose.material[at];
          fresh.hasEmission204 |= m.alpha!=0 && (m.emit[0] || m.emit[1] || m.emit[2]);
          if (m.alpha > 0 && m.alpha < 255)
            fresh.partialAlpha = true;
          a[1] = m.nx;
          a[2] = m.ny;
          a[3] = m.alpha;
          auto *b = packBytes.data() + n * 8 + i * 4;
          std::memcpy(b, m.bright, 3);
          b[3] = m.ao;
          auto *s = packBytes.data() + n * 12 + i * 4;
          std::memcpy(s, m.spec, 3);
          s[3] = m.depth;
          auto *e = packBytes.data() + n * 16 + i * 4;
          std::memcpy(e, m.emit, 3);
          e[3] = 255;
        }
      }
    for (unsigned i = 0; i < (fresh.material ? 5u : 2u); ++i) {
      if (reuse) {
        glBindTexture(GL_TEXTURE_2D, fresh.tex[i]);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, pose.width, pose.height,
                        GL_RGBA, GL_UNSIGNED_BYTE,
                        packBytes.data() + n * 4 * i);
      } else
        fresh.tex[i] = texture(GL_RGBA8, pose.width, pose.height, GL_RGBA,
                               GL_UNSIGNED_BYTE, packBytes.data() + n * 4 * i);
    }
    counts.uploads += fresh.material ? 5 : 2;
    counts.uploaded_bytes += bytes;
    check("sprite upload");
    if (charge) {
      const auto elapsed = native_diagnostics159::clock_ns() - started;
      ++spriteUploads198; ++counts.scheduled_sprite_uploads198;
      spriteUploadNs198 += elapsed; counts.sprite_upload_ns198 += elapsed;
    }
    if (pose.gpu_identity) {
      cacheOrder.push_front(pose.gpu_identity);
      fresh.recent = cacheOrder.begin();
      try {
        auto inserted = cache.emplace(pose.gpu_identity, fresh);
        guard.active = false;
        cacheBytes += bytes;
        return inserted.first->second;
      } catch (...) {
        cacheOrder.pop_front();
        throw;
      }
    }
    transient = fresh;
    guard.active = false;
    return transient;
  }
  void uploadLights(const LightingFrame *light) {
    if (!light || uploadedLighting == light)
      return;
    uploadedLighting = light;
    const auto &points = light->gpu_points();
    bool lightsChanged = lightRows.size() != points.size() * 8;
    bool curvesChanged = curveRows.size() != points.size() * 257;
    lightRows.resize(points.size() * 8);
    curveRows.resize(points.size() * 257);
    for (size_t i = 0; i < points.size(); ++i) {
      const auto &p = points[i];
      const float row[] = {p.x, p.y, p.radius, 0, p.r, p.g, p.b, p.intensity};
      auto *dest = lightRows.data() + i * 8;
      if (std::memcmp(dest, row, sizeof(row))) {
        std::memcpy(dest, row, sizeof(row));
        lightsChanged = true;
      }
      auto *curve = curveRows.data() + i * 257;
      if (std::memcmp(curve, p.flat_curve.data(), 257 * sizeof(float))) {
        std::memcpy(curve, p.flat_curve.data(), 257 * sizeof(float));
        curvesChanged = true;
      }
    }
    if (!points.empty()) {
      if (lightsChanged)
        update(lightsTex, GL_RGBA, GL_FLOAT, 2, int(points.size()), lightRows.data());
      if (curvesChanged)
        update(curvesTex, GL_RED, GL_FLOAT, 257, int(points.size()), curveRows.data());
    }
    const int columns = std::max(1, light->gpu_columns()),
              rows = std::max(1, light->gpu_rows());
    const bool resizeCells = lightCellColumns != columns || lightCellRows != rows;
    bool cellsChanged = resizeCells;
    cellRows.resize(size_t(columns) * rows * 8);
    const auto &sourceCells = light->gpu_cells();
    for (size_t i = 0; i < cellRows.size() / 8; ++i) {
      for (unsigned k = 0; k < 8; ++k) {
        const uint16_t id = i < sourceCells.size() && k < sourceCells[i].count
                                ? sourceCells[i].ids[k] + 1 : 0;
        auto &previous = cellRows[i * 8 + k];
        if (previous != id) { previous = id; cellsChanged = true; }
      }
    }
    if (resizeCells) {
      glBindTexture(GL_TEXTURE_2D, cellsTex);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_R16UI, columns * 8, rows, 0,
                   GL_RED_INTEGER, GL_UNSIGNED_SHORT, cellRows.data());
      cellsBytes = cellRows.size() * sizeof(uint16_t);
      lightCellColumns = columns;
      lightCellRows = rows;
      ++counts.uploads;
      counts.uploaded_bytes += cellsBytes;
    } else if (cellsChanged) {
      update(cellsTex, GL_RED_INTEGER, GL_UNSIGNED_SHORT, columns * 8, rows,
             cellRows.data());
    }
    // These are the existing upload comparisons, not a new full-frame hash.
    // A new LightingFrame object with identical spatial data can reuse its
    // GPU field; camera/animation/light/cell changes invalidate it immediately.
    if(lightsChanged||curvesChanged||cellsChanged)++lightRevision163;
    check("lighting upload");
  }

  void releaseField163(bool programs) {
    if(fieldFbo163)glDeleteFramebuffers(1,&fieldFbo163);
    glDeleteTextures(3,fieldTex163.data());fieldTex163={};fieldFbo163=0;
    fieldWidth163=fieldHeight163=fieldWorldWidth163=fieldWorldHeight163=0;
    fieldRevision163=0;
    if(programs)for(GLuint* p:{&fieldProgram163,&fieldSpriteProgram163,&fetchFieldSprite210})if(*p){locations.erase(*p);glDeleteProgram(*p);*p=0;}
  }
  bool prepareField163(const LightingFrame* light) {
    if(!lightingTest163||fieldUnavailable163||!light)return false;
    const int fw=(w*2+7)/8+1,fh=(visible*2+7)/8+1;
    // A separate bounded workspace, never an unbounded sprite-cache increase.
    // Base tier permits6MiB, expanded tier16MiB. Large combined zoom views
    // keep the original lighting rather than probing a huge allocation.
    const size_t budget=std::min<size_t>(16u<<20,cacheLimit()/16);
    if(uint64_t(fw)*fh*3*8>budget||fw>textureLimit162||fh>textureLimit162){
      fieldBudgetExceeded163=true;
      if(fieldFbo163){glUseProgram(spriteProgram);releaseField163(false);target();}
      return false;
    }
    if(fieldRevision163==lightRevision163&&fieldWorldWidth163==w*2&&
       fieldWorldHeight163==visible*2&&!light->gpu_points().empty()){
      if(!fieldUsedFrame163)++counts.light_field_reused_frames;
      fieldUsedFrame163=true;return true;
    }
    check("before lighting field");
    try {
      if(!fieldSpriteProgram163){
        const auto source=field_sprite_shader163();
        fieldSpriteProgram163=program(source.c_str(),vertex,true);
        if(fetchSprite210) {
          try { fetchFieldSprite210=program(fetch_source210(source).c_str(),vertex,true); }
          catch (const Error&) { fetchFieldSprite210=0; }
        }
      }
      if(light->gpu_points().empty())return true; // Exact static material branch.
      if(!fieldProgram163)fieldProgram163=program(light_field_shader163);
      if(!fieldFbo163||fieldWidth163!=fw||fieldHeight163!=fh){
        releaseField163(false);glGenFramebuffers(1,&fieldFbo163);glBindFramebuffer(GL_FRAMEBUFFER,fieldFbo163);
        glGenTextures(3,fieldTex163.data());
        for(unsigned i=0;i<3;++i){glBindTexture(GL_TEXTURE_2D,fieldTex163[i]);
          glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
          glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
          glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,fw,fh,0,GL_RGBA,GL_HALF_FLOAT,nullptr);
          glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+i,GL_TEXTURE_2D,fieldTex163[i],0);
        }
        const GLenum buffers[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1,GL_COLOR_ATTACHMENT2};glDrawBuffers(3,buffers);
        const GLenum error=glGetError();if(error==contextLost)throw ContextLost("GPU context was lost.");
        if(error!=GL_NO_ERROR||glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw Error("Half-float lighting target unavailable");
        fieldWidth163=fw;fieldHeight163=fh;
      }
      glBindFramebuffer(GL_FRAMEBUFFER,fieldFbo163);glViewport(0,0,fw,fh);glBindVertexArray(vao);
      glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_SCISSOR_TEST);
      glUseProgram(fieldProgram163);
      bindTexture(fieldProgram163,Uniform::cells,6,cellsTex);bindTexture(fieldProgram163,Uniform::lights,7,lightsTex);bindTexture(fieldProgram163,Uniform::curves,8,curvesTex);
      glUniform2i(uniform(fieldProgram163,Uniform::cellSize),light->gpu_columns(),light->gpu_rows());
      glUniform2f(uniform(fieldProgram163,Uniform::world),w*2,visible*2);
      glUniform4f(uniform(fieldProgram163,Uniform::rect),0,0,fw,fh);glUniform2f(uniform(fieldProgram163,Uniform::target),fw,fh);
      glDrawArrays(GL_TRIANGLE_FAN,0,4);++counts.draws;++counts.light_field_passes;
      counts.light_field_samples+=uint64_t(fw)*fh;
      counts.light_field_light_evaluations+=uint64_t(fw)*fh*8; // Conservative shader-loop budget.
      check("lighting field");fieldRevision163=lightRevision163;
      fieldWorldWidth163=w*2;fieldWorldHeight163=visible*2;
      fieldUsedFrame163=true;target();return true;
    } catch(const ContextLost&) {throw;}
      catch(const Error&) {
        // Optional target/shader support must not break the proven renderer.
        // Clear only errors caused by this isolated probe, then restore target.
        for(unsigned n=0;n<16;++n){const auto e=glGetError();if(e==contextLost)throw ContextLost("GPU context was lost.");if(e==GL_NO_ERROR)break;}
        releaseField163(true);fieldUnavailable163=true;target();return false;
      }
  }

public:
  void setLightingTest163(bool enabled){lightingTest163=enabled;}
  void setTest162(bool enabled,float zoom){test162=enabled;zoom162=std::isfinite(zoom)?std::max(.05f,std::min(8.f,zoom)):1.f;}
  bool optimization_test162() const override{return test162;}
  bool begin(uint8_t *data, size_t stride, int width, int height, int shown,
             const uint8_t *colors, bool hd) override {
    frameGood = false;
    bloom.collecting=false;
    classic169.frame();
    if(hd&&classic169.memory())classic169.destroy(true);
    indexed = nullptr;
    if (!data || !colors || width <= 0 || height <= 0 ||
        stride < size_t(width) || shown <= 0)
      return false;
    for (unsigned i = 0; i < 16; ++i) {
      GLenum error = glGetError();
      if (error == GL_NO_ERROR)
        break;
      if (error == contextLost)
        throw ContextLost("GPU context was lost.");
      if (i == 15)
        throw Error("GPU context has unresolved errors.");
    }
    if (!hd)
      trimHD(false);
    else if (cacheLimit() == 0) {
      trimHD();
      return false;
    }
    hdMode = hd;
    init(hd);
    enforceCacheLimit();
    if(!test162||!hd)lowDensity162=false;
    else if(zoom162<=.70f)lowDensity162=true;
    else if(zoom162>=.75f)lowDensity162=false;
    allocate(width, height, std::min(shown, height), hd && !lowDensity162 ? 2 : 1);
    bloom.collecting=false;
    bloom.hasMaterial=false;
    if(hd && bloomRequested && bloom.eligible(w*density,visible*density)) {
      if(!bloom.failed)try {
        const bool newTargets=!bloom.emission || bloom.width!=w*density || bloom.height!=visible*density;
        bloom.prepare(w*density,visible*density);
        bloom.collecting=true;
        if(newTargets) {
          attachedEmission204=~GLuint(0);
          target();
          if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw Error("World bloom attachment unavailable");
          check("world bloom attachment");
        }
      }catch(const ContextLost&){throw;}
       catch(const Error&){bloom.release(true);bloom.failed=true;}
    }else if(bloom.emission || (!bloomRequested && bloom.failed)) bloom.release(true);
    indexed = data;
    pitch = stride;
    palette = colors;
    spriteUploads198 = 0; spriteUploadNs198 = 0; admitted198 = {};
    uploadedLighting = nullptr;fieldUsedFrame163=false;fieldBudgetExceeded163=false;
    if(!lightingTest163&&(fieldFbo163||fieldProgram163||fieldSpriteProgram163)){glUseProgram(patchProgram);releaseField163(true);}
    inFog = false;
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    if(!test162||!paletteUploaded162||std::memcmp(paletteBytes162.data(),palette,1024)){
      update(paletteTex, GL_RGBA, GL_UNSIGNED_BYTE, 256, 1, palette);
      std::memcpy(paletteBytes162.data(),palette,1024);paletteUploaded162=true;
    }
    if (hd && (!hdQuantizer->prepared_once ||
               !std::equal(hdQuantizer->prepared_wpe.begin(),
                           hdQuantizer->prepared_wpe.end(), palette))) {
      hdQuantizer->prepare(palette);
      update(nearestTex, GL_RED_INTEGER, GL_UNSIGNED_BYTE, 256, 128,
             hdQuantizer->nearest.data());
    }
    target();
    glDisable(GL_BLEND);
    const GLfloat zero[4] = {0, 0, 0, 0};
    glClearBufferfv(GL_COLOR, 0, zero);
    if (owned)
      glClearBufferfv(GL_COLOR, 1, zero);
    if (bloom.collecting) glClearBufferfv(GL_COLOR,2,zero);
    std::fill(dirty.begin(), dirty.end(), 2);
    x0 = y0 = 0;
    x1 = w;
    y1 = visible;
    std::fill(levels.begin(), levels.end(), 31);
    frameGood = true;
    return true;
  }
  void retire(size_t offset, size_t count) override { mark(offset, count, 2); }
  void underlay(size_t offset, size_t count) override {
    mark(offset, count, 1);
  }
  void flushRect162(int x0,int y0,int x1,int y1) {
    target();
    glDisable(GL_BLEND);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, int(pitch));
    glBindTexture(GL_TEXTURE_2D, indexTex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, x0, y0, x1 - x0, y1 - y0, GL_RED_INTEGER,
                    GL_UNSIGNED_BYTE, indexed + size_t(y0) * pitch + x0);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, w);
    glBindTexture(GL_TEXTURE_2D, dirtyTex);
    glTexSubImage2D(GL_TEXTURE_2D, 0, x0, y0, x1 - x0, y1 - y0, GL_RED_INTEGER,
                    GL_UNSIGNED_BYTE, dirty.data() + size_t(y0) * w + x0);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    if(classic169.enabled()) {
      classic169.patchCpu(indexTex,dirtyTex,x0,y0,x1,y1,counts);
      counts.uploads+=2;counts.uploaded_bytes+=size_t(x1-x0)*(y1-y0)*2;
      for(int y=y0;y<y1;++y)std::fill(dirty.begin()+size_t(y)*w+x0,dirty.begin()+size_t(y)*w+x1,0);
      return;
    }
    if (owned) {
      glReadBuffer(GL_COLOR_ATTACHMENT1);
      glBindTexture(GL_TEXTURE_2D, ownedRead);
      glCopyTexSubImage2D(GL_TEXTURE_2D, 0, x0 * density, y0 * density,
                          x0 * density, y0 * density, (x1 - x0) * density,
                          (y1 - y0) * density);
      ++counts.copies;counts.copied_pixels+=uint64_t(x1-x0)*(y1-y0)*density*density;
      glReadBuffer(GL_COLOR_ATTACHMENT0);
    }
    glUseProgram(patchProgram);
    bindTexture(patchProgram, Uniform::indices, 0, indexTex);
    bindTexture(patchProgram, Uniform::dirty, 1, dirtyTex);
    bindTexture(patchProgram, Uniform::palette, 2, paletteTex);
    bindTexture(patchProgram, Uniform::coverage, 3,
                ownedRead ? ownedRead : paletteTex);
    glUniform1i(uniform(patchProgram, Uniform::density), density);
    glUniform1i(uniform(patchProgram, Uniform::hasCoverage),owned!=0);
    quad(patchProgram, x0 * density, y0 * density, x1 * density, y1 * density);
    counts.uploads += 2;
    counts.uploaded_bytes += size_t(x1 - x0) * (y1 - y0) * 2;
    for (int y = y0; y < y1; ++y)
      std::fill(dirty.begin() + size_t(y) * w + x0,
                dirty.begin() + size_t(y) * w + x1, 0);
  }
  void flushPending169() {
    if(!frameGood||x0>=x1||y0>=y1||inFog)return;
    if(!test162){flushRect162(x0,y0,x1,y1);clearDirty();check("Classic patch");return;}
    const int left=x0,right=x1,top=y0,bottom=y1;
    auto span=[&](int y){int a=left,b=right;const auto* row=dirty.data()+size_t(y)*w;
      while(a<b&&!row[a])++a;while(b>a&&!row[b-1])--b;return std::pair<int,int>{a,b};};
    struct Rect{int l,t,r,b;};std::array<Rect,4> rects{};unsigned groups=0;uint64_t area=0;
    for(int y=top;y<bottom;){auto row=span(y);int next=y+1;while(next<bottom&&span(next)==row)++next;
      if(row.first<row.second){if(groups==rects.size()){groups=5;break;}
        rects[groups++]={row.first,y,row.second,next};area+=uint64_t(row.second-row.first)*(next-y);}
      y=next;
    }
    const uint64_t full=uint64_t(right-left)*(bottom-top);
    // Saving bytes alone does not justify more calls. Permit at most four
    // draws, at least half the area saved, and 32Ki logical pixels saved per
    // additional draw. Small platform patches keep a single submission.
    if(!groups){clearDirty();return;}
    if(groups>4||(groups>1&&(area*2>full||full-area<uint64_t(groups-1)*32768)))flushRect162(left,top,right,bottom);
    else{for(unsigned i=0;i<groups;++i){const auto& r=rects[i];flushRect162(r.l,r.t,r.r,r.b);}++counts.compact_patches;}
    clearDirty();check("Classic cost-gated patch162");
  }
  void flush() override {
    flushPending169();
    if(frameGood&&!inFog&&classic169.enabled()){classic169.resolveColor(fbo,paletteTex,counts);target();}
  }
  bool classic_enable169(uint64_t epoch,bool mutableAssets) override {
    if(!frameGood||hdMode)return false;
    return classic169.enable(w,visible,epoch,mutableAssets,counts);
  }
  bool classic_active169() const override {return frameGood&&classic169.enabled();}
  void classic_clear169() override {
    if(classic_active169()){std::fill(dirty.begin(),dirty.end(),0);clearDirty();}
  }
  bool classic_position169(const uint8_t* pointer,size_t stride,int& x,int& y) const override {
    if(!classic_active169()||stride!=pitch)return false;
    const uintptr_t offset=reinterpret_cast<uintptr_t>(pointer)-reinterpret_cast<uintptr_t>(indexed);
    if(offset>=pitch*size_t(visible)||offset%pitch>=size_t(w))return false;
    x=int(offset%pitch);y=int(offset/pitch);return true;
  }
  bool classic_has169(uint64_t key,int width,int height) const override {return classic_active169()&&classic169.has(key,width,height);}
  bool classic_draw169(const ClassicBitmap169& image,const ClassicDraw169& options) override {
    if(!classic_active169())return false;
    flushPending169();return classic169.draw(image,options,counts);
  }
  bool classic_shadow_ready184(uint64_t epoch) override {
    if(!frameGood||!hdMode||inFog||shadow184.unavailable)return false;
    try{shadow184.prepare(epoch);return true;}
    catch(const ContextLost&){throw;}
    catch(const std::exception&){shadow184.destroy(true);shadow184.unavailable=true;restoreOptionalTarget166();return false;}
  }
  bool classic_shadow_has184(uint64_t key,int width,int height) const override {
    return frameGood&&hdMode&&!inFog&&!shadow184.unavailable&&shadow184.has(key,width,height);
  }
  bool classic_shadow_draw184(const ClassicBitmap169& image,const ClassicDraw169& o) override {
    if(!frameGood||!hdMode||inFog||!shadow184.shader||shadow184.unavailable||!image.identity||
       image.width<=0||image.height<=0||image.width>textureLimit162||image.height>textureLimit162||
       uint64_t(image.width)*image.height*2>ClassicShadow184::budget||
       o.effect!=1||!o.table||o.table_size!=256||o.zero_transparent)return false;
    const int left=std::max({0,o.left,o.x}),top=std::max({0,o.top,o.y});
    const int right=int(std::min({int64_t(w),int64_t(o.right),int64_t(o.x)+image.width}));
    const int bottom=int(std::min({int64_t(visible),int64_t(o.bottom),int64_t(o.y)+image.height}));
    if(left>=right||top>=bottom)return true;
    GLuint mask=0;
    try{mask=shadow184.upload(image,o,counts);}
    catch(const ContextLost&){throw;}
    catch(const std::exception&){shadow184.destroy(true);shadow184.unavailable=true;restoreOptionalTarget166();return false;}
    if(!mask)return false;
    flush();
    // The caller resolves deferred Classic terrain/fog in this ROI first.
    // Refresh its authoritative CPU indices without reading the GPU. Exact
    // shadow results live in ownership G and therefore survive this upload.
    glPixelStorei(GL_UNPACK_ROW_LENGTH,int(pitch));glBindTexture(GL_TEXTURE_2D,indexTex);
    glTexSubImage2D(GL_TEXTURE_2D,0,left,top,right-left,bottom-top,GL_RED_INTEGER,
                   GL_UNSIGNED_BYTE,indexed+size_t(top)*pitch+left);
    glPixelStorei(GL_UNPACK_ROW_LENGTH,0);++counts.uploads;counts.uploaded_bytes+=size_t(right-left)*(bottom-top);
    copyBackground(left*density,top*density,right*density,bottom*density);
    target();glReadBuffer(GL_COLOR_ATTACHMENT1);glBindTexture(GL_TEXTURE_2D,ownedRead);
    glCopyTexSubImage2D(GL_TEXTURE_2D,0,left*density,top*density,left*density,top*density,(right-left)*density,(bottom-top)*density);
    ++counts.copies;counts.copied_pixels+=uint64_t(right-left)*(bottom-top)*density*density;
    glReadBuffer(GL_COLOR_ATTACHMENT0);glDisable(GL_BLEND);const GLuint p=shadow184.shader;glUseProgram(p);
    bindTexture(p,Uniform::background,0,snapshot);bindTexture(p,Uniform::coverage,1,ownedRead);
    bindTexture(p,Uniform::palette,2,paletteTex);bindTexture(p,Uniform::indices,3,indexTex);
    bindTexture(p,Uniform::nearest,4,nearestTex);bindTexture(p,Uniform::diffuseTex,5,mask);bindTexture(p,Uniform::dark,6,shadow184.table);
    glUniform1i(uniform(p,Uniform::density),density);glUniform2f(uniform(p,Uniform::sourceOrigin),float(o.x),float(o.y));
    glUniform2i(uniform(p,Uniform::sourceSize),image.width,image.height);glUniform1i(uniform(p,Uniform::flipped),o.flipped);
    quad(p,left*density,top*density,right*density,bottom*density);target();check("Classic shadow184");return true;
  }
  bool admit_sprite_upload198(const Pose& pose, const Pose* second) override {
    admitted198 = {pose.gpu_identity, second ? second->gpu_identity : 0};
    unsigned cold = 0;
    for (auto id : admitted198) if (id && cache.find(id) == cache.end()) ++cold;
    // Submit a whole warp pair atomically. An indivisible transfer may run
    // longer than the slice; at least one visible request advances each frame.
    if (!cold || !spriteUploads198 || (spriteUploads198 + cold <= 8 && spriteUploadNs198 < 2000000)) return true;
    admitted198 = {}; ++counts.deferred_sprites198;
    return false;
  }
  bool draw(const Pose &pose, int cx, int cy, bool flip, const uint8_t *tint,
            bool shadow, const DrawOptions &options,
            const LightingFrame *light) override {
    if (!frameGood || !hdMode)
      return false;
    if (pose.empty() || pose.width <= 0 || pose.height <= 0 ||
        options.opacity == 0)
      return true;
    const Pose* warp=options.effect==SpriteEffect::Warp?options.warp_texture179:nullptr;
    if(options.effect==SpriteEffect::Warp) {
      // Both immutable uploads must fit together so LRU eviction cannot remove
      // the mask while the second texture is being uploaded. Missing/transient
      // mappings consume nothing and retain the caller's original fallback.
      if(!warp || warp->empty() || warp->width<=0 || warp->height<=0 ||
         !warp->gpu_identity || !pose.gpu_identity || warp->gpu_identity==pose.gpu_identity)return false;
      const uint64_t pairBytes=uint64_t(pose.width)*pose.height*(pose.material?20u:8u)
          +uint64_t(warp->width)*warp->height*(warp->material?20u:8u);
      if(pairBytes>cacheLimit())return false;
    }
    const int64_t left64 =
                      int64_t(cx) * 2 +
                      (flip ? -int64_t(pose.left) - pose.width : pose.left),
                  top64 = int64_t(cy) * 2 + pose.top;
    if (left64 >= w * 2 || top64 >= visible * 2 || left64 + pose.width <= 0 ||
        top64 + pose.height <= 0)
      return true;
    // A verified opaque tile replaces every sample in its logical footprint.
    // Its Classic underlay is already in the indexed plane; uploading that
    // underlay only to overwrite it immediately costs a patch pass and copy.
    // Keep the normal barrier whenever pending writes extend outside the tile.
    const bool coversPending =
        options.opaque_terrain && !shadow && !flip && !pose.material &&
        options.effect == SpriteEffect::Normal && options.opacity >= 255 &&
        pose.left == 0 && pose.top == 0 && pose.width == 64 &&
        pose.height == 64 && pose.stride == 64 && x0 >= cx && y0 >= cy &&
        x1 <= cx + 32 && y1 <= cy + 32;
    if (coversPending) {
      for (int y = y0; y < y1; ++y)
        std::fill(dirty.begin() + size_t(y) * w + x0,
                  dirty.begin() + size_t(y) * w + x1, 0);
      clearDirty();
    } else {
      if(test162&&options.opaque_terrain&&!shadow&&!flip&&!pose.material&&
         options.effect==SpriteEffect::Normal&&options.opacity>=255&&pose.left==0&&pose.top==0&&
         pose.width==64&&pose.height==64&&pose.stride==64){
        for(int y=std::max(0,cy);y<std::min(visible,cy+32);++y)
          for(int x=std::max(0,cx);x<std::min(w,cx+32);++x){auto& d=dirty[size_t(y)*w+x];if(d==1)d=0;}
      }
      flush();
    }
    // Refraction can sample the neighbour just beyond a cropped visible edge.
    // Cache the complete 64x64 tile while rasterizing only the requested crop.
    Pose complete=pose;if(activeWater164){complete.width=64;complete.height=64;}
    if(activeFoliage165)complete=activeFoliage165->atlas;
    const uint64_t uploadsBefore165=counts.uploads,bytesBefore165=counts.uploaded_bytes;
    auto &cached = upload(complete);
    const GLuint warpTexture=warp?upload(*warp).tex[0]:cached.tex[0];
    if(activeFoliage165){counts.foliage_atlas_uploads+=counts.uploads-uploadsBefore165;counts.foliage_atlas_uploaded_bytes+=counts.uploaded_bytes-bytesBefore165;}
    const int left = int(left64), top = int(top64), right = left + pose.width,
              bottom = top + pose.height;
    // Diffuse terrain outside every light cell needs neither the lighting
    // lookup nor the shader's material branch. Match CPU rectangle culling;
    // material sprites still require sun/ambient lighting with zero point lights.
    const bool lit = light && light->enabled && !shadow && !options.unlit180 && options.effect!=SpriteEffect::Warp &&
        options.effect!=SpriteEffect::Brighten &&
        (cached.material || (options.flat_terrain_lighting &&
          light->affects_rectangle(left, top, right, bottom)));
    uploadLights(lit ? light : nullptr);
    bool fieldLit=lit&&effectFieldAvailable166()&&prepareField163(light);
    if(fieldLit)fieldLit=prepareEffectField166();
    GLuint drawProgram=activeWater164?(activeWater164->heat165?(fieldLit?heatFieldProgram165:heatProgram165):(fieldLit?waterFieldProgram164:waterProgram164)):
      activeFoliage165?(fieldLit?foliageFieldProgram165:foliageProgram165):(fieldLit?fieldSpriteProgram163:spriteProgram);
    if(lit){
      const uint64_t samples=uint64_t(std::max(0,std::min(w*2,right)-std::max(0,left)))*std::max(0,std::min(visible*2,bottom)-std::max(0,top))*density*density/4;
      counts.lighting_fragment_samples+=samples;
      if(!fieldLit&&!light->gpu_points().empty())counts.lighting_fragment_light_evaluations+=samples*8;
    }
    const bool readsDestination = cached.partialAlpha || shadow || options.opacity < 255 ||
        options.effect == SpriteEffect::Additive || options.effect == SpriteEffect::Cloak ||
        options.effect == SpriteEffect::Warp;
    if (readsDestination) {
      const bool neighbor = options.effect == SpriteEffect::Cloak || activeWater164 || activeFoliage165;
      const GLuint fetch = drawProgram == spriteProgram ? fetchSprite210 :
                           drawProgram == fieldSpriteProgram163 ? fetchFieldSprite210 : 0;
      if (!neighbor && fetch) drawProgram=fetch;
      else {
        // Local alpha, warp and additive blends sample precisely gl_FragCoord.
        const int padLeft=neighbor ? 4 : 0;
        const int padRight=options.effect==SpriteEffect::Cloak ? 8 : padLeft;
        copyBackground(int(std::floor((left-padLeft)*density*.5f)),int(std::floor(top*density*.5f)),
                       int(std::ceil((right+padRight)*density*.5f)),int(std::ceil(bottom*density*.5f)));
      }
    }
    target();
    glUseProgram(drawProgram);
    const Uniform names[] = {Uniform::diffuseTex, Uniform::auxiliaryTex,
                             Uniform::brightTex, Uniform::specTex,
                             Uniform::emitTex};
    for (unsigned i = 0; i < 5; ++i)
      bindTexture(drawProgram, names[i], i,
                  cached.tex[i] ? cached.tex[i] : cached.tex[0]);
    if(activeWater164) {
      for(unsigned i=0;i<(activeWater164->heat165?2u:4u);++i)bindTexture(drawProgram,names[i+1],i+1,waterTextures164[i]);
      if(!activeWater164->heat165)bindTexture(drawProgram,Uniform::waterLast164,12,waterTextures164[4]);
      glUniform2f(uniform(drawProgram,Uniform::waterOrigin164),activeWater164->world_x*2,activeWater164->world_y*2);
      glUniform3f(uniform(drawProgram,Uniform::waterFrame164),activeWater164->frame/24.f,
        (activeWater164->frame&1)*.5f,.1f-.2f*std::max(0.f,std::min(1.f,activeWater164->camera_ratio)));
    }
    if(activeFoliage165){const auto& f=*activeFoliage165;
      // At most 928 bytes, normally much smaller. These O(width+height) maps
      // replace the old O(width*height) temporary RGBA image and repeated
      // per-pixel coordinate work. Floating contraction in GLSL otherwise
      // changes exact +/-0.5 sway ties and can move a complete row by a pixel.
      std::array<GLuint,232> map{};
      const int xwords=(f.width+3)/4,ywords=(f.height+3)/4,shiftStart=xwords+ywords;
      for(int x=0;x<f.width;++x){const unsigned tx=std::min<unsigned>(f.crop_width-1,unsigned(x/f.scale));map[x/4]|=tx<<((x%4)*8);}
      for(int y=0;y<f.height;++y){const unsigned ty=std::min<unsigned>(f.crop_height-1,unsigned(y/f.scale));
        const int shift=int(std::round(f.sway*(1.f-float(y)/f.height)));
        map[xwords+y/4]|=ty<<((y%4)*8);map[shiftStart+y/10]|=unsigned(shift+2)<<((y%10)*3);
      }
      const int vectors=(shiftStart+(f.height+9)/10+3)/4;
      glUniform4i(uniform(drawProgram,Uniform::foliageCrop165),f.crop_x,f.crop_y,f.crop_width,f.crop_height);
      glUniform4i(uniform(drawProgram,Uniform::foliageLayout165),f.width,xwords,shiftStart,f.height);
      glUniform4uiv(uniform(drawProgram,Uniform::foliageMap165),vectors,map.data());
      counts.foliage_mapping_entries+=f.width+2*f.height;
      counts.foliage_mapping_bytes+=size_t(vectors)*16;
    }
    bindTexture(drawProgram, Uniform::warpTex179, 13, warpTexture);
    bindTexture(drawProgram, Uniform::background, 5, snapshot);
    bindTexture(drawProgram, Uniform::cells, 6, cellsTex);
    bindTexture(drawProgram, Uniform::lights, 7, lightsTex);
    bindTexture(drawProgram, Uniform::curves, 8, curvesTex);
    glUniform2f(uniform(drawProgram, Uniform::sourceOrigin), left, top);
    glUniform2f(uniform(drawProgram, Uniform::warpOrigin179),
        warp?int64_t(cx)*2+warp->left:0, warp?int64_t(cy)*2+warp->top:0);
    glUniform2i(uniform(drawProgram, Uniform::sourceSize), pose.width,
                pose.height);
    glUniform3f(uniform(drawProgram, Uniform::tint), tint[0], tint[1],
                tint[2]);
    glUniform3f(uniform(drawProgram, Uniform::solid), options.solid[0],
                options.solid[1], options.solid[2]);
    glUniform1f(uniform(drawProgram, Uniform::sampleScale),2.f/density);
    glUniform1i(uniform(drawProgram, Uniform::flipped), flip);
    glUniform1i(uniform(drawProgram, Uniform::material), cached.material);
    glUniform1i(uniform(drawProgram, Uniform::lighting), lit);
    glUniform1i(uniform(drawProgram, Uniform::terrain),
                options.flat_terrain_lighting);
    glUniform1i(uniform(drawProgram, Uniform::shadow), shadow);
    glUniform1i(uniform(drawProgram, Uniform::effect), int(options.effect));
    glUniform1i(uniform(drawProgram, Uniform::cloakThreshold),
                int(options.cloak_threshold));
    glUniform1f(uniform(drawProgram, Uniform::opacity),
                std::min(255u, options.opacity));
    glUniform2i(uniform(drawProgram, Uniform::cellSize),
                lit ? light->gpu_columns() : 1, lit ? light->gpu_rows() : 1);
    glUniform2f(uniform(drawProgram, Uniform::world), w * 2, h * 2);
    auto half = lit ? light->gpu_base_half() : LightVector{0, 0, 1};
    glUniform3f(uniform(drawProgram, Uniform::baseHalf), half.x, half.y,
                half.z);
    if(fieldLit){
      bindTexture(drawProgram,Uniform::fieldXTex,9,fieldTex163[0]);
      bindTexture(drawProgram,Uniform::fieldYTex,10,fieldTex163[1]);
      bindTexture(drawProgram,Uniform::fieldZTex,11,fieldTex163[2]);
      glUniform2f(uniform(drawProgram,Uniform::fieldExtent),std::max(1,fieldWidth163),std::max(1,fieldHeight163));
      glUniform1i(uniform(drawProgram,Uniform::fieldPresent),!light->gpu_points().empty());
    }
    if(bloom.collecting) {
      if(lit && cached.hasEmission204 && (options.effect==SpriteEffect::Normal || options.effect==SpriteEffect::Additive))
        bloom.hasMaterial=true;
      glEnable(GL_BLEND);
      glBlendEquation(GL_FUNC_ADD);
      glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    }else glDisable(GL_BLEND);
    quad(drawProgram, left*density*.5f, top*density*.5f, right*density*.5f, bottom*density*.5f);
    if(bloom.collecting)glDisable(GL_BLEND);
    check("sprite draw");
    return true;
  }
  bool draw_water164(const Pose& pose,int cx,int cy,const WaterSurface164& water,
                    const DrawOptions& options,const LightingFrame* light) override {
    if(!frameGood||!hdMode||pose.material||pose.stride!=64||pose.left||pose.top||pose.width>64||pose.height>64||
       !water.mask||water.mask->width!=64||water.mask->height!=64||!water.mask_identity||!pose.gpu_identity)return false;
    if(pose.empty()||pose.width<=0||pose.height<=0||int64_t(cx)*2>=w*2||int64_t(cy)*2>=visible*2||
       int64_t(cx)*2+pose.width<=0||int64_t(cy)*2+pose.height<=0)return true;
    const Image* images[5]={water.mask,water.heat165?water.noise165:water.normals[0][0],water.normals[0][1],water.normals[1][0],water.normals[1][1]};
    const uint64_t ids[5]={water.mask_identity,water.heat165?water.noise_identity165:water.normal_identity[0][0],water.normal_identity[0][1],water.normal_identity[1][0],water.normal_identity[1][1]};
    const unsigned imageCount=water.heat165?2:5;
    size_t bytes=64*64*8;
    for(unsigned i=0;i<imageCount;++i){const auto* image=images[i];if(!image||!ids[i]||image->width==0||image->height==0||
      image->width>512||image->height>512||image->rgba.size()!=size_t(image->width)*image->height*4)return false;bytes+=image->rgba.size();}
    // All five immutable inputs and the base tile fit simultaneously in the
    // same existing LRU budget. No water-only unbounded cache is introduced.
    if(bytes>cacheLimit()||!(water.heat165?prepareHeatProgram165():prepareWaterProgram164()))return false;
    // A large previous transient sprite must not evict water inputs while we
    // bind the remaining five textures. The whole immutable working set was
    // budget-checked above; each fresh upload is at the head of the same LRU.
    deletePose(transient);
    for(unsigned i=0;i<imageCount;++i)waterTextures164[i]=uploadWaterImage164(*images[i],ids[i]);
    activeWater164=&water;
    struct Reset{const WaterSurface164*& p;~Reset(){p=nullptr;}}reset{activeWater164};
    const uint8_t white[3]={255,255,255};
    const bool result=draw(pose,cx,cy,false,white,false,options,light);
    if(result){const uint64_t samples=uint64_t(std::max(0,std::min(w*2,cx*2+pose.width)-std::max(0,cx*2)))*std::max(0,std::min(visible*2,cy*2+pose.height)-std::max(0,cy*2))*density*density/4;
      if(water.heat165){++counts.heat_draws;counts.heat_fragment_samples+=samples;}else{++counts.water_draws;counts.water_fragment_samples+=samples;}}
    return result;
  }
  bool draw_foliage165(const FoliageSurface165& f,int left,int top,const DrawOptions& options,const LightingFrame* light) override {
    const auto& atlas=f.atlas;
    if(!frameGood||!hdMode||atlas.empty()||atlas.material||!atlas.gpu_identity||atlas.width<=0||atlas.height<=0||atlas.stride<atlas.width||
       atlas.width>2048||atlas.height>2048||atlas.width>textureLimit162||atlas.height>textureLimit162||
       uint64_t(atlas.width)*atlas.height*8>cacheLimit()||
       f.crop_x<0||f.crop_y<0||f.crop_width<=0||f.crop_height<=0||f.crop_width>256||f.crop_height>256||
       int64_t(f.crop_x)+f.crop_width>atlas.width||int64_t(f.crop_y)+f.crop_height>atlas.height||
       f.width<=0||f.height<=0||f.width>384||f.height>384||!std::isfinite(f.scale)||f.scale<=0||f.scale>1.5f||
       f.width!=std::max(1,int(std::round(f.crop_width*f.scale)))||f.height!=std::max(1,int(std::round(f.crop_height*f.scale)))||
       !std::isfinite(f.sway)||std::abs(f.sway)>1.5f||left < -32768||top < -32768||
       int64_t(left)+f.width+4>65536||int64_t(top)+f.height>65536)return false;
    if(left>=w*2||top>=visible*2||left+f.width+4<=0||top+f.height<=0)return true;
    if(!prepareFoliageProgram165())return false;
    activeFoliage165=&f;
    struct Reset{const FoliageSurface165*& p;~Reset(){p=nullptr;}}reset{activeFoliage165};
    // Only geometry and a non-null marker are used from this pose; upload()
    // receives the separately validated immutable atlas, never this footprint.
    const Pose footprint{left,top,f.width+4,f.height,f.width+4,atlas.first};
    const uint8_t white[3]={255,255,255};
    const bool result=draw(footprint,0,0,false,white,false,options,light);
    if(result){++counts.foliage_draws;counts.foliage_fragment_samples+=uint64_t(std::max(0,std::min(w*2,left+f.width+4)-std::max(0,left)))*std::max(0,std::min(visible*2,top+f.height)-std::max(0,top))*density*density/4;}
    return result;
  }
  bool draw_stars162(const Pose& atlas,const std::vector<StarQuad162>& quads) override {
    if(!test162||!frameGood||!hdMode||atlas.empty()||atlas.material||atlas.width<=0||atlas.height<=0||atlas.stride<atlas.width)return false;
    if(quads.empty())return true;
    if(atlas.width>textureLimit162||atlas.height>textureLimit162||uint64_t(atlas.width)*atlas.height>4u*1024u*1024u
       ||uint64_t(atlas.width)*atlas.height*8>cacheLimit())return false;
    // Validate everything before consuming any draw, so fallback is atomic.
    for(const auto& q:quads)if(q.width<=0||q.height<=0||q.tx<0||q.ty<0
        ||int64_t(q.tx)+q.width>atlas.width||int64_t(q.ty)+q.height>atlas.height
        ||q.left < -32768||q.top < -32768||int64_t(q.left)+q.width>65536||int64_t(q.top)+q.height>65536)return false;
    // Compile/allocate optional batch state before consuming any star pixels.
    // Rejection leaves the caller free to draw the exact original crop order.
    if(!prepareStars166())return false;
    flush();
    auto& cached=upload(atlas);
    struct Box{int l,t,r,b;};
    std::vector<Box> occupied,copies;occupied.reserve(256);copies.reserve(256);
    starVertices162.clear();
    const auto overlaps=[](const Box&a,const Box&b){return a.l<b.r&&b.l<a.r&&a.t<b.b&&b.t<a.b;};
    const auto area=[](const Box&a){return int64_t(a.r-a.l)*(a.b-a.t);};
    auto submit=[&](){
      if(starVertices162.empty())return;
      // Only merge nearby copy rectangles when the saved driver call justifies
      // the bounded extra bandwidth. Never turn a sparse field into a full
      // viewport copy for each batch.
      for(const auto& b:copies)copyBackground(b.l,b.t,b.r,b.b);
      target();glBindVertexArray(starVao162);glBindBuffer(GL_ARRAY_BUFFER,starBuffer162);
      glBufferData(GL_ARRAY_BUFFER,starVertices162.size()*sizeof(float),starVertices162.data(),GL_STREAM_DRAW);
      glUseProgram(starProgram162);glUniform2f(uniform(starProgram162,Uniform::target),w*density,visible*density);
      glUniform1f(uniform(starProgram162,Uniform::sampleScale),2.f/density);
      bindTexture(starProgram162,Uniform::diffuseTex,0,cached.tex[0]);
      bindTexture(starProgram162,Uniform::background,5,snapshot);glDisable(GL_BLEND);
      glDrawArrays(GL_TRIANGLES,0,GLsizei(starVertices162.size()/4));
      ++counts.draws;++counts.star_batches;counts.batched_stars+=occupied.size();
      counts.uploaded_bytes+=starVertices162.size()*sizeof(float);++counts.uploads;
      starVertices162.clear();occupied.clear();copies.clear();
    };
    const float scale=density*.5f;
    for(const auto& q:quads){
      Box box{std::max(0,int(std::floor(q.left*scale))),std::max(0,int(std::floor(q.top*scale))),
              std::min(w*density,int(std::ceil((q.left+q.width)*scale))),std::min(visible*density,int(std::ceil((q.top+q.height)*scale)))};
      if(box.l>=box.r||box.t>=box.b)continue;
      // Each batch reads one pre-batch destination. An overlap is an order
      // barrier, preserving the original per-star integer alpha rounding.
      if(occupied.size()>=256||std::any_of(occupied.begin(),occupied.end(),[&](const Box& b){return overlaps(b,box);}))submit();
      occupied.push_back(box);
      bool merged=false;
      for(auto& b:copies){
        Box joined{std::min(b.l,box.l),std::min(b.t,box.t),std::max(b.r,box.r),std::max(b.b,box.b)};
        if(area(joined)<=area(b)+area(box)+512 && area(joined)<=65536){b=joined;merged=true;break;}
      }
      if(!merged)copies.push_back(box);
      const float l=q.left*scale,t=q.top*scale,r=(q.left+q.width)*scale,b=(q.top+q.height)*scale;
      const float x=q.tx-q.left,y=q.ty-q.top,xx=x,yy=y;
      const float vertices[]={l,t,x,y,r,t,xx,y,r,b,xx,yy,l,t,x,y,r,b,xx,yy,l,b,x,yy};
      starVertices162.insert(starVertices162.end(),std::begin(vertices),std::end(vertices));
    }
    submit();glBindBuffer(GL_ARRAY_BUFFER,0);check("ordered star batch162");return true;
  }
  void setBloom204(bool requested) { bloomRequested=requested; }
  void resolveBloom204() {
    if(!bloom.collecting)return;
    bloom.collecting=false;
    target();
    if(!bloom.hasMaterial)return;
    try {
      bloom.blur();
      check("emission blur");
      target();
      bloom.composite();
      check("emission resolve");
      ++counts.bloom_frames204;
    }catch(const ContextLost&){throw;}
     catch(const Error&){
       glDisable(GL_BLEND);
       bloom.release(true);
       bloom.failed=true;
       target();
     }
  }
  void begin_fog() override {
    if (hdMode||classic169.enabled())
      flushPending169();
    resolveBloom204();
    inFog = true;
    // The compact GPU path never touches the viewport-sized CPU level plane.
    // Initialize lazily only when the original per-pixel path is requested.
    fogLevelsInitialized165=false;
  }
  bool fog_grid165(const FogGrid165& grid) override {
    if(frameGood&&inFog&&classic169.enabled()) {
      if(!classic169.fogGrid(grid,counts))return false;
      inFog=false;target();return true;
    }
    if(!frameGood||!hdMode||!inFog||!grid.valid()||fogGridUnavailable165||
       grid.width>textureLimit162||grid.height>textureLimit162)return false;
    const size_t bytes=size_t(grid.width)*grid.height;
    if(std::any_of(grid.levels,grid.levels+bytes,[](uint8_t v){return v>31;}))return false;
    try {
      if(!fogGridProgram165){const auto source=fog_grid_shader165();fogGridProgram165=program(source.c_str(),vertex,false,false,false,true);}
      const bool resized=grid.width!=fogGridWidth165||grid.height!=fogGridHeight165;
      if(resized||!fogGridTex165){
        GLuint next=texture(GL_R8UI,grid.width,grid.height,GL_RED_INTEGER,GL_UNSIGNED_BYTE,grid.levels);
        try{check("fog grid texture165");}catch(...){glDeleteTextures(1,&next);throw;}
        glDeleteTextures(1,&fogGridTex165);fogGridTex165=next;
        fogGridWidth165=grid.width;fogGridHeight165=grid.height;
        ++counts.uploads;counts.uploaded_bytes+=bytes;counts.fog_grid_upload_bytes+=bytes;
        fogGridBytes165.assign(grid.levels,grid.levels+bytes);
      }else if(fogGridBytes165.size()!=bytes||std::memcmp(fogGridBytes165.data(),grid.levels,bytes)){
        update(fogGridTex165,GL_RED_INTEGER,GL_UNSIGNED_BYTE,grid.width,grid.height,grid.levels);
        counts.fog_grid_upload_bytes+=bytes;
        fogGridBytes165.assign(grid.levels,grid.levels+bytes);
      }
      check("fog grid inputs165");
    }catch(const ContextLost&){throw;}
    catch(const Error&){fogGridUnavailable165=true;return false;}
    activeFogGrid165=&grid;
    struct Reset{const FogGrid165*& p;~Reset(){p=nullptr;}}reset{activeFogGrid165};
    end_fog(grid.dark);++counts.fog_grid_passes;return true;
  }
  void fog(int x, int y, unsigned light) override {
    if (hdMode && inFog && x >= 0 && y >= 0 && x < w && y < visible){
      if(!fogLevelsInitialized165){std::fill(levels.begin(),levels.end(),31);fogLevelsInitialized165=true;}
      levels[size_t(y) * w + x] = uint8_t(std::min(31u, light));
      ++counts.fog_cpu_sample_calls;
    }
  }
  void end_fog(const uint8_t *dark) override {
    if (!frameGood || !inFog)
      return;
    inFog = false;
    if (!hdMode) {
      std::fill(dirty.begin(), dirty.end(), 2);
      x0 = y0 = 0;
      x1 = w;
      y1 = visible;
      return;
    }
    if (!dark)
      return;
    copyBackground(0, 0, w * density, visible * density);
    target();
    glReadBuffer(GL_COLOR_ATTACHMENT1);
    glBindTexture(GL_TEXTURE_2D, ownedRead);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, w * density,
                        visible * density);
    ++counts.copies;counts.copied_pixels+=uint64_t(w)*visible*density*density;
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glDisable(GL_BLEND);
    if(!activeFogGrid165){
      if(!fogLevelsInitialized165){std::fill(levels.begin(),levels.end(),31);fogLevelsInitialized165=true;}
      update(levelTex, GL_RED_INTEGER, GL_UNSIGNED_BYTE, w, visible,levels.data());
    }
    if(!test162||!darkUploaded162||std::memcmp(darkBytes162.data(),dark,8192)){
      update(darkTex, GL_RED_INTEGER, GL_UNSIGNED_BYTE, 256, 32, dark);
      std::memcpy(darkBytes162.data(),dark,8192);darkUploaded162=true;
    }
    const GLuint fogPass=activeFogGrid165?fogGridProgram165:fogProgram;
    glUseProgram(fogPass);
    bindTexture(fogPass, Uniform::background, 0, snapshot);
    bindTexture(fogPass, Uniform::coverage, 1, ownedRead);
    bindTexture(fogPass, Uniform::palette, 2, paletteTex);
    bindTexture(fogPass, Uniform::levels, 3, activeFogGrid165?fogGridTex165:levelTex);
    bindTexture(fogPass, Uniform::indices, 4, indexTex);
    bindTexture(fogPass, Uniform::dark, 5, darkTex);
    bindTexture(fogPass, Uniform::nearest, 6, nearestTex);
    glUniform1i(uniform(fogPass, Uniform::density), density);
    if(activeFogGrid165){const auto& g=*activeFogGrid165;
      glUniform4i(uniform(fogPass,Uniform::fogOrigin165),g.camera_x,g.camera_y,g.base_tile_x,g.base_tile_y);}
    quad(fogPass, 0, 0, w * density, visible * density);
    target();
    check("fog");
  }
  bool sync_indexed(int left, int top, int right, int bottom,
                    const Palette &quantizer) override {
    if (!frameGood)
      return false;
    left = std::max(0, left);
    top = std::max(0, top);
    right = std::min(w, right);
    bottom = std::min(visible, bottom);
    if (left >= right || top >= bottom)
      return true;
    if(classic169.enabled()) {
      flushPending169();classic169.read(indexed,pitch,left,top,right,bottom,counts);target();return true;
    }
    flush();
    const int rw = (right - left) * density, rh = (bottom - top) * density;
    const size_t pixels = size_t(rw) * rh;
    if (pixels > 4u * 1024u * 1024u)
      throw Error("GPU Classic effect exceeds synchronization limit");
    readback.resize(pixels * 4);
    target();
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glReadPixels(left * density, top * density, rw, rh, GL_RGBA,
                 GL_UNSIGNED_BYTE, readback.data());
    readbackOwned.resize(pixels * 4);
    glReadBuffer(GL_COLOR_ATTACHMENT1);
    glReadPixels(left * density, top * density, rw, rh, GL_RGBA,
                 GL_UNSIGNED_BYTE, readbackOwned.data());
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    counts.readback_pixels += pixels * 2;
    check("Classic effect synchronization");
    for (int y = top; y < bottom; ++y)
      for (int x = left; x < right; ++x) {
        unsigned sums[3] = {};
        bool hasOwned = false,exact=true;
        const auto exactIndex=readbackOwned[(size_t((y-top)*density)*rw+(x-left)*density)*4+1];
        for (int yy = 0; yy < density; ++yy)
          for (int xx = 0; xx < density; ++xx) {
            auto *p = readback.data() + (size_t((y - top) * density + yy) * rw +
                                         (x - left) * density + xx) *
                                            4;
            const auto* ownership=readbackOwned.data()+size_t(p-readback.data());
            hasOwned |= ownership[0] != 0;
            exact &= ownership[0]==128 && ownership[1]==exactIndex;
            for (int c = 0; c < 3; ++c)
              sums[c] += p[c];
          }
        if(exact){indexed[size_t(y)*pitch+x]=exactIndex;continue;}
        if (!hasOwned)
          continue;
        unsigned n = density * density;
        indexed[size_t(y) * pitch + x] =
            quantizer.index((sums[0] + n / 2) / n, (sums[1] + n / 2) / n,
                            (sums[2] + n / 2) / n);
      }
    return true;
  }
  void rgba_rect(int left, int top, int right, int bottom,
                 uint32_t value) override {
    if (!frameGood)
      return;
    left = std::max(0, left);
    top = std::max(0, top);
    right = std::min(w, right);
    bottom = std::min(visible, bottom);
    if (left >= right || top >= bottom)
      return;
    flush();
    target();
    glDisable(GL_BLEND);
    glUseProgram(solidProgram);
    glUniform4f(uniform(solidProgram, Uniform::value), (value & 255) / 255.f,
                ((value >> 8) & 255) / 255.f, ((value >> 16) & 255) / 255.f,
                1.f);
    quad(solidProgram, left * density, top * density, right * density,
         bottom * density);
    check("overlay");
  }
  void trimHD(bool recreateClassic = true) {
    if (!hdMode && cache.empty() && !transient.tex[0] && !spriteProgram &&
        !hdQuantizer && packBytes.empty() && readback.empty() &&
        readbackOwned.empty() && levels.empty() && density != 2)
      return;
    glUseProgram(patchProgram);bloom.release(true);releaseField163(true);shadow184.destroy(true);
    for (auto &entry : cache)
      deletePose(entry.second);
    std::unordered_map<uint64_t, CachedPose>().swap(cache);
    cacheOrder.clear();
    cacheBytes = 0;
    deletePose(transient);
    std::vector<uint8_t>().swap(packBytes);
    std::vector<uint8_t>().swap(readback);
    std::vector<uint8_t>().swap(readbackOwned);
    std::vector<uint8_t>().swap(levels);
    hdQuantizer.reset();
    uploadedLighting = nullptr;
    GLuint textures[] = {darkTex, nearestTex, lightsTex, cellsTex, curvesTex,fogGridTex165};
    glDeleteTextures(6, textures);
    darkTex = nearestTex = lightsTex = cellsTex = curvesTex = 0;
    fogGridTex165=0;fogGridWidth165=fogGridHeight165=0;fogGridUnavailable165=false;
    activeFogGrid165=nullptr;fogLevelsInitialized165=false;std::vector<uint8_t>().swap(fogGridBytes165);
    cellsBytes = 0;
    lightCellColumns = lightCellRows = 0;
    std::vector<float>().swap(lightRows);
    std::vector<float>().swap(curveRows);
    std::vector<uint16_t>().swap(cellRows);
    // Deleted programs remain live while current. Switch to a retained Classic
    // program so a paused game does not keep the HD shader allocation alive.
    if (spriteProgram || fogProgram)
      glUseProgram(patchProgram);
    for (GLuint *p : {&spriteProgram, &fetchSprite210, &fogProgram, &starProgram162, &waterProgram164, &waterFieldProgram164,
                     &heatProgram165,&heatFieldProgram165,&foliageProgram165,&foliageFieldProgram165,&fogGridProgram165}) {
      if (*p) {
        locations.erase(*p);
        glDeleteProgram(*p);
        *p = 0;
      }
    }
    if(starVao162)glDeleteVertexArrays(1,&starVao162);
    if(starBuffer162)glDeleteBuffers(1,&starBuffer162);
    starVao162=starBuffer162=0;std::vector<float>().swap(starVertices162);
    hdMode = false;darkUploaded162=false;waterUnavailable164=false;activeWater164=nullptr;waterTextures164={};
    heatUnavailable165=foliageUnavailable165=false;activeFoliage165=nullptr;
    starUnavailable166=waterFieldUnavailable166=heatFieldUnavailable166=foliageFieldUnavailable166=false;
    if (allocatedHd) {
      frameGood = false;
      indexed = nullptr;
      inFog = false;
      if (recreateClassic && fbo)
        allocate(w, h, visible, 1);
    }
    check("Remastered resource trim");
  }
  void destroy(bool haveContext) {
    timestamps198().reset(haveContext);
    bloom.release(haveContext);
    classic169.destroy(haveContext);
    shadow184.destroy(haveContext);
    if (haveContext) {
      glUseProgram(0);releaseField163(true);
      for (auto &p : cache)
        deletePose(p.second);
      deletePose(transient);
      GLuint textures[] = {color,    owned,      ownedRead,  snapshot,
                           indexTex, dirtyTex,   paletteTex, levelTex,
                           darkTex,  nearestTex, lightsTex,  cellsTex,
                           curvesTex,fogGridTex165};
      glDeleteTextures(14, textures);
      if (fbo)
        glDeleteFramebuffers(1, &fbo);
      if (vao)
        glDeleteVertexArrays(1, &vao);
      if(starVao162)glDeleteVertexArrays(1,&starVao162);
      if(starBuffer162)glDeleteBuffers(1,&starBuffer162);
      for (GLuint p : {patchProgram, spriteProgram, fetchSprite210, fogProgram, solidProgram,starProgram162,waterProgram164,waterFieldProgram164,
                       heatProgram165,heatFieldProgram165,foliageProgram165,foliageFieldProgram165,fogGridProgram165})
        if (p)
          glDeleteProgram(p);
    }
    locations.clear();
    *this = Renderer{};
  }
  unsigned textureId() const { return frameGood ? color : 0; }
  int width() const { return w * density; }
  int height() const { return visible * density; }
  int fullHeight() const { return h * density; }
  int shown() const { return visible * density; }
  bool good() const { return frameGood; }
  Statistics stats() const {
    auto out = counts;
    out.classic_texture_bytes=classic169.memory();
    out.optimization_test=test162;out.water_fallback=waterUnavailable164;
    out.heat_fallback=heatUnavailable165;out.foliage_fallback=foliageUnavailable165;
    out.fog_grid_fallback=fogGridUnavailable165;
    out.lighting_test=lightingTest163;out.lighting_fallback=fieldUnavailable163||fieldBudgetExceeded163;
    out.star_fallback166=starUnavailable166;out.water_field_fallback166=waterFieldUnavailable166;
    out.heat_field_fallback166=heatFieldUnavailable166;out.foliage_field_fallback166=foliageFieldUnavailable166;
    out.light_field_budget=std::min<size_t>(16u<<20,cacheLimit()/16);
    out.light_field_spacing=8;out.light_field_bytes=size_t(fieldWidth163)*fieldHeight163*3*8;
    out.hd_asset_bytes = cacheBytes + transient.bytes;
    out.hd_cached_poses = cache.size();
    out.hd_transient_bytes = transient.bytes;
    out.hd_staging_bytes = starVertices162.capacity()*sizeof(float)+packBytes.capacity() + readback.capacity() +
                           readbackOwned.capacity() + levels.capacity() + fogGridBytes165.capacity() +
                           (lightRows.capacity() + curveRows.capacity()) * sizeof(float) +
                           cellRows.capacity() * sizeof(uint16_t) +
                           (hdQuantizer ? sizeof(Palette) : 0);
    out.configured_hd_asset_limit = cacheLimit();
    out.hd_asset_limit = hdMode ? cacheLimit() : 0;
    out.world_density = fbo ? density : 0;
    out.bloom_bytes204 = bloom.emission ? Bloom204::bytesFor(bloom.width,bloom.height) : 0;
    out.bloom_low_pixels204 = size_t(bloom.lowWidth)*bloom.lowHeight;
    out.world_target_bytes =
        fbo ? size_t(w) * visible *
                  (allocatedHd ? (density * density * 12 + 3) : 6)
            : 0;
    out.hd_resource_bytes = out.bloom_bytes204 + shadow184.memory() + (darkTex ? 8192 : 0) + (nearestTex ? 32768 : 0) +
                            (lightsTex ? 512 * 8 * 4 : 0) +
                            (curvesTex ? 512 * 257 * 4 : 0) + cellsBytes + out.light_field_bytes+
                            (fogGridTex165?size_t(fogGridWidth165)*fogGridHeight165:0);
    out.texture_bytes = out.hd_asset_bytes + out.world_target_bytes +
                        out.hd_resource_bytes + out.classic_texture_bytes + (paletteTex ? 1024 : 0);
    return out;
  }
};
Renderer renderer;
} // namespace
remastered::live::SceneSink &scene() { return renderer; }
unsigned world_texture() { return renderer.textureId(); }
int world_width() { return renderer.width(); }
int world_height() { return renderer.height(); }
int world_full_height() { return renderer.fullHeight(); }
int visible_height() { return renderer.shown(); }
bool valid() { return renderer.good(); }
void release() { renderer.destroy(true); }
void abandon() { renderer.destroy(false); }
void trim_hd_resources() { renderer.trimHD(); }
Statistics statistics() { return renderer.stats(); }
DiagnosticFrame198::DiagnosticFrame198() { timestamps198().begin_frame(); }
DiagnosticFrame198::~DiagnosticFrame198() { timestamps198().end_frame(); }
void use_automatic_optimizations166(float zoom,bool enhancedEffects){
  renderer.setTest162(true,zoom);
  renderer.setLightingTest163(enhancedEffects);
}
void set_bloom204(bool enabled){renderer.setBloom204(enabled);}
void resolve_bloom204(){renderer.resolveBloom204();}
void set_optimization_test(bool enabled,float zoom){renderer.setTest162(enabled,zoom);}
void set_lighting_test163(bool enabled){renderer.setLightingTest163(enabled);}
} // namespace gpu
} // namespace stardroid
