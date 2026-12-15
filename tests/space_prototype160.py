"""Private-copy renderer experiment. Never modifies the production source tree."""
def candidate(stage):
    terrain = stage / 'native/remastered/terrain.h'
    text = terrain.read_text()
    replacements = {
        'bool opaque = true;': 'bool opaque = true;\n        bool empty_alpha160 = true;',
        'fresh.opaque &= c[3]==255;': 'fresh.opaque &= c[3]==255;\n                fresh.empty_alpha160 &= c[3]==0;',
        '        const auto* texels=(effects_enabled_': '        if(tile->empty_alpha160)return true; // Water preserves source alpha; foliage is separate.\n        const auto* texels=(effects_enabled_',
    }
    for old, new in replacements.items():
        assert text.count(old) == 1, old
        text = text.replace(old, new)
    terrain.write_text(text)
    renderer = stage / 'native/gpu_renderer.cpp'
    text = renderer.read_text()
    begin = text.index('  void flush() override {')
    end = text.index('  bool draw(const Pose', begin)
    old = text[begin:end]
    body = old[old.index('    target();'):old.index('    clearDirty();')]
    helper = '  void flushRect160(int x0,int y0,int x1,int y1) {\n' + body + '  }\n'
    replacement = helper + '''  void flush() override {
    if (!frameGood || x0 >= x1 || y0 >= y1 || inFog)return;
    const int left=x0,right=x1,top=y0,bottom=y1;
    auto span=[&](int y){
      int a=left,b=right;const auto* row=dirty.data()+size_t(y)*w;
      while(a<b&&!row[a])++a;while(b>a&&!row[b-1])--b;
      return std::pair<int,int>{a,b};
    };
    unsigned groups=0;uint64_t area=0;int previousLeft=-1,previousRight=-1;
    for(int y=top;y<bottom;++y){
      auto row=span(y);area+=unsigned(row.second-row.first);
      if(row.first!=row.second&&(row.first!=previousLeft||row.second!=previousRight))++groups;
      previousLeft=row.first;previousRight=row.second;
    }
    if(!area){clearDirty();return;}
    // At most32 compact rectangles, only when they remove at least25% of
    // the upload/copy area. Dense patches retain the existing single barrier.
    if(groups>32||area*4>uint64_t(right-left)*(bottom-top)*3){
      flushRect160(left,top,right,bottom);
    }else{
      int y=top;
      while(y<bottom){auto row=span(y);int next=y+1;
        while(next<bottom&&span(next)==row)++next;
        if(row.first!=row.second)flushRect160(row.first,y,row.second,next);
        y=next;
      }
    }
    clearDirty();check("Classic compact patch160");
  }
'''
    text = text[:begin] + replacement + text[end:]
    old = '''    } else {
      flush();
    }
    auto &cached = upload(pose);'''
    new = '''    } else {
      if(options.opaque_terrain&&!shadow&&!flip&&!pose.material&&
         options.effect==SpriteEffect::Normal&&options.opacity>=255&&
         pose.left==0&&pose.top==0&&pose.width==64&&pose.height==64&&pose.stride==64){
        // A verified opaque tile replaces its own Classic base. Foreground
        // writes (kind2) and every dirty pixel outside this tile stay ordered.
        for(int y=std::max(0,cy);y<std::min(visible,cy+32);++y)
          for(int x=std::max(0,cx);x<std::min(w,cx+32);++x){
            auto& d=dirty[size_t(y)*w+x];if(d==1)d=0;
          }
      }
      flush();
    }
    auto &cached = upload(pose);'''
    assert text.count(old) == 1
    renderer.write_text(text.replace(old, new))

def instrument(stage):
    terrain = stage / 'native/remastered/terrain.h'
    text = terrain.read_text()
    if 'bool empty_alpha160' not in text:
        text = text.replace('bool opaque = true;', 'bool opaque = true;\n        bool empty_alpha160 = true;')
        text = text.replace('fresh.opaque &= c[3]==255;', 'fresh.opaque &= c[3]==255;\n                fresh.empty_alpha160 &= c[3]==0;')
    text = text.replace('namespace stardroid { namespace remastered { namespace live {', 'namespace stardroid { namespace remastered { namespace live {\ninline uint64_t space_tiles160=0,space_empty_tiles160=0,space_stars160=0;')
    text = text.replace('                        const Pose pose{left,top,star.w', '                        ++space_stars160;\n                        const Pose pose{left,top,star.w')
    text = text.replace('        const auto* tile = get(id, creep);', '        ++space_tiles160;\n        const auto* tile = get(id, creep);\n        if(tile&&tile->empty_alpha160)++space_empty_tiles160;')
    terrain.write_text(text)
    renderer = stage / 'native/gpu_renderer.cpp'
    text = renderer.read_text().replace('glCopyTexSubImage2D(', 'countedCopy160(')
    renderer.write_text('''#include <GLES3/gl3.h>
#include <cstdint>
uint64_t copies160=0,copyPixels160=0;
static void countedCopy160(GLenum t,GLint l,GLint xo,GLint yo,GLint x,GLint y,GLsizei w,GLsizei h){
 ++copies160;copyPixels160+=uint64_t(w)*h;glCopyTexSubImage2D(t,l,xo,yo,x,y,w,h);
}
''' + text)
