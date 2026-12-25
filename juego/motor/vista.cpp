#include "vista.h"
#include <zlib.h>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
extern "C" const unsigned char font_start[], font_end[];
namespace magos {
static const char* const worldVert = R"(#version 300 es
precision highp float;
layout(location=0) in vec3 position;
layout(location=1) in vec4 paint;
layout(location=2) in vec4 normal;
layout(location=3) in vec2 st;
uniform mat4 vp;
out highp vec3 pos;
out highp vec3 norm;
out highp vec2 uv;
out highp vec3 color;
flat out highp int kind;
void main(){
    gl_Position=vp*vec4(position,1.0);
    pos=position;
    norm=normal.xyz;
    color=paint.rgb;
    kind=int(paint.w*255.0+0.5);
    uv=st;
}
)";
static const char* const worldFrag = R"(#version 300 es
precision highp float;
precision highp sampler2DShadow;
in vec3 pos;
in vec3 norm;
in vec2 uv;
in vec3 color;
flat in int kind;
uniform sampler2D font;
uniform sampler2DShadow shadows;
uniform vec3 eye;
uniform float time;
uniform float dusk;
uniform float inside;
uniform float hasMap;
uniform vec2 middle;
// Posición y radio de las luces cercanas, y su color ya multiplicado por la intensidad.
uniform vec4 lamp[4];
uniform vec3 tone[4];
uniform int lit;
out vec4 outColor;
vec3 glare(vec4 place,vec3 color,vec3 N) {
    vec3 d=place.xyz-pos;
    float k=max(0.,1.-dot(d,d)/(place.w*place.w));
    return color*(k*k*(.32+.68*max(dot(N,normalize(d+vec3(0.,.001,0.))),0.)));
}
float grain(vec2 a) {
    vec3 p=fract(vec3(a.xyx)*vec3(.1031,.1030,.0973));
    p+=dot(p,p.yzx+33.33);
    return fract((p.x+p.y)*p.z);
}
void main() {
    if(kind==11){
        vec2 st=abs(uv*2.-1.);
        outColor=vec4(color,.46*(1.-smoothstep(.2,1.,dot(st,st))));
        return;
    }
    if(kind==16){
        float d=length(uv*2.-1.);
        float a=max(0.,1.-d);
        outColor=vec4(color,a*a);
        return;
    }
#ifndef SOLIDO
    if(kind==6){
        if(texture(font,uv).r<.37)discard;
    }
#endif
    float night=smoothstep(.5,1.,dusk);
    vec3 haze=mix(mix(vec3(.80,.87,1.),vec3(.95,.63,.70),smoothstep(0.,.55,dusk)),vec3(.215,.165,.42),night);
    float dist=length(pos-eye);
    float t=clamp(dist*.0046,0.,1.);
    float fog=t*(.15+.60*t);
    if(kind==7)fog=.52;
    if(kind==10)fog=.12;
    if(inside>.5){
        haze=vec3(.13,.09,.27);
        fog=clamp(dist*.0045,0.,.3);
    }
    vec3 c=color;
    vec3 N=norm;
    if(kind==5){
        // Ondas deformadas entre sí para que no se vea la repetición.
        vec2 a=pos.xz;
        vec2 q=a+1.3*vec2(sin(a.y*.37+time*.5),cos(a.x*.31-time*.4));
        float w=sin(q.x*1.9+q.y*.6+time*.3)+sin(q.y*2.3-q.x*.9+time)+sin((q.x+q.y)*1.3-time*.7);
        float wide=sin(a.x*.071+sin(a.y*.05)*2.)*sin(a.y*.063-time*.05);
        float near=1.-smoothstep(12.,150.,dist);
        c=mix(vec3(.10,.34,.72),vec3(.15,.70,.80),.42+.16*wide+.085*w*near);
        vec3 V=(eye-pos)/dist;
        float glance=pow(1.-clamp(V.y,0.,1.),5.);
        c=mix(c,vec3(.27,.23,.56)+.03*w*near,dusk*.8);
        // De refilón refleja el horizonte.
        c=mix(c,haze*(.86+.10*w*near),glance*.62);
        c+=mix(vec3(.38),vec3(.62,.42,.36),dusk)*(1.-smoothstep(.05,.30,abs(w-1.25+.5*wide)))*smoothstep(.1,.75,.5+.5*sin(q.x*.43+time*.2)*sin(q.y*.52))*near*.62;
        fog=smoothstep(90.,420.,dist)*.8;
    }else if(kind==10){
        c=mix(mix(vec3(.74,.80,1.),c,smoothstep(-.86,.47,N.y)),haze,.72*dusk);
    }else if(kind!=1 && kind!=6){
        const vec3 sun=vec3(-.413,.829,.377);
        float sunny=max(dot(sun,N),0.);
        float shade=1.;
        if(hasMap>0. && kind!=7){
            // Sobre una pared la muestra se separa de ella para que no se dé sombra a sí misma.
            vec3 q=pos+N*.17*(1.-abs(N.y));
            vec2 st=(q.xz-middle-vec2(-.5,.455)*q.y)/180.+.5;
            float depth=1.-(pos.y+2.+.09+.05*(1.-sunny))/72.;
            vec2 edge=abs(st-.5);
            shade=max(texture(shadows,vec3(st,depth)),smoothstep(.43,.49,max(edge.x,edge.y)));
        }
        float close=clamp(1.-dist*.021,0.,1.);
        if(kind==3||kind==17){
            // Plano de la pieza: el suelo usa x y z; las paredes, el largo y la altura.
            vec2 a=abs(N.y)>.6?pos.xz:vec2(abs(N.x)>abs(N.z)?pos.z:pos.x,pos.y);
            vec2 size=kind==3?(abs(N.y)>.6?vec2(1.7,1.7):vec2(1.5,.72)):vec2(3.1,.42);
            if(kind==17&&abs(N.y)<=.6)a=a.yx;
            vec2 q=a/size;
            float row=floor(q.y);
            q.x+=.5*mod(row,2.)+(kind==17?.37*row:0.);
            vec2 cell=floor(q),edge=abs(fract(q)-.5);
            float g=grain(cell+7.);
            c*=1.+(g-.5)*(kind==3?.13:.17);
            float line=max(smoothstep(.5-.03/size.x*1.2,.5,edge.x),smoothstep(.5-.03/size.y*1.2,.5,edge.y));
            c*=1.-.2*line*close;
        }else if(kind==4||kind==9){
            c+=(grain(floor(pos.xz*9.))-.5)*.045*close;
            c+=.022*sin(pos.x*.31+2.*sin(pos.z*.17));
        }else if(kind==13){
            vec2 p=floor(pos.xz/1.25);
            c*=mod(p.x+p.y,2.)>.5?1.:.83;
        }
        vec3 light;
        if(inside>.5){
            light=vec3(.47,.43,.63)+.07*N.y+vec3(.10,.09,.13)*max(dot(N,vec3(.35,.8,.48)),0.);
        }else{
            light=vec3(.70,.74,.88)+.061*N.y+vec3(.36,.31,.21)*sunny*shade;
            light=mix(light,vec3(.68,.62,.76)+shade*sunny*vec3(.48,.30,.16),smoothstep(0.,.55,dusk)*.92);
            light=mix(light,vec3(.36,.34,.62)+.14*sunny*shade,night);
        }
        // Sin bucle: con índices variables el emulador de Android llega a leer fuera de la lista y se cierra.
        if(lit>0)light+=glare(lamp[0],tone[0],N)+glare(lamp[1],tone[1],N)+glare(lamp[2],tone[2],N)+glare(lamp[3],tone[3],N);
        if(kind==2||kind==8||kind==12||kind==15){
            vec3 V=normalize(eye-pos);
            vec3 refl=reflect(-V,N);
            float rim=1.-abs(dot(N,V));
            float spec=pow(max(0.,dot(refl,sun)),30.);
            if(kind==2)c=mix(c*.7,vec3(.62,.72,1.),.55*smoothstep(-.4,.9,refl.y))+.12*rim;
            if(kind==8)c+=vec3(.13,.13,.17)*(rim*rim+.4*max(refl.y,0.))+.4*spec*shade;
            if(kind==12){
                c+=vec3(.30,.22,.08)*(rim*rim+.8*max(refl.y,0.))+.6*spec;
                light=max(light,vec3(.72));
            }
            if(kind==15)c=mix(c,vec3(.3,.36,.6),smoothstep(.39,.66,-refl.y)*.65)+spec*.7;
        }
        c*=min(light,vec3(1.22,1.18,1.2));
    }
    outColor=vec4(mix(c,haze,fog),1.);
}
)";
static const char* const shadowVert = R"(#version 300 es
precision highp float;
layout(location=0) in vec3 p;
uniform vec2 middle;
void main(){
    gl_Position=vec4((p.xz-middle-vec2(-.50,.455)*p.y)/90.,1.-2.*(p.y+2.)/72.,1.);
}
)";
static const char* const shadowFrag = R"(#version 300 es
precision mediump float;
void main(){}
)";
static const char* const skyVert = R"(#version 300 es
precision highp float;
uniform vec3 forward,side,up;
out highp vec3 ray;
void main(){
    vec2 p=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);
    ray=forward+p.x*side+p.y*up;
    gl_Position=vec4(p,1.,1.);
}
)";
static const char* const skyFrag = R"(#version 300 es
precision highp float;
in vec3 ray;
out vec4 outColor;
uniform float dusk;
uniform float time;
void main(){
    vec3 d=normalize(ray);
    vec3 sky=mix(vec3(.93,.90,1.),vec3(.42,.72,1.),smoothstep(-.1,.40,d.y));
    sky=mix(sky,vec3(.27,.38,.92),smoothstep(.3,1.,d.y));
    vec3 sunset=mix(vec3(1.,.73,.58),vec3(.88,.42,.66),smoothstep(.0,.30,d.y));
    sunset=mix(sunset,vec3(.27,.20,.60),smoothstep(.12,.70,d.y));
    sky=mix(sky,sunset,smoothstep(0.,.55,dusk));
    float night=smoothstep(.5,1.,dusk);
    sky=mix(sky,mix(vec3(.33,.20,.55),vec3(.055,.05,.23),smoothstep(-.07,.5,d.y)),night);
    // Dos capas de estrellas que parpadean y una banda de polvo violeta.
    float show=smoothstep(.35,.95,dusk)*smoothstep(.03,.3,d.y);
    if(show>0.){
        vec2 q=d.xz/(.35+d.y);
        for(int i=0;i<2;i++){
            vec2 grid=q*(i==0?26.:55.);
            float star=fract(sin(dot(floor(grid),vec2(12.9898,78.233)))*43758.5453);
            float blink=.72+.28*sin(time*(1.+3.*star)+star*900.);
            vec2 off=vec2(fract(star*57.),fract(star*131.))*.5-.25;
            sky+=step(i==0?.955:.93,star)*show*blink*(1.-smoothstep(.03,i==0?.15:.12,length(fract(grid)-.5-off)));
        }
        float band=q.x*.8+q.y*.5+.18*sin(q.x*3.)+.1*sin(q.y*7.);
        sky+=vec3(.20,.10,.30)*show*exp(-band*band*9.);
    }
    // Una luna enorme sobre las torres.
    vec3 m=normalize(vec3(.46,.44,-.80));
    float a=dot(d,m),disk=smoothstep(.9945,.9951,a);
    vec2 s=vec2(dot(d,normalize(cross(vec3(0.,1.,0.),m))),d.y-m.y*a);
    float crater=.10*smoothstep(.035,.02,length(s-vec2(.03,.02)))+.08*smoothstep(.026,.016,length(s+vec2(.035,.025)))
        +.07*smoothstep(.02,.012,length(s-vec2(-.02,.045)));
    float moon=smoothstep(.12,.7,dusk);
    sky=mix(sky,vec3(1.,.96,.84)-crater,disk*(.35+.65*moon));
    sky+=vec3(.75,.62,.85)*(.30*pow(max(a,0.),60.)+.12*pow(max(a,0.),9.))*moon;
    outColor=vec4(sky,1.);
}
)";
static const char* const overlayVert = R"(#version 300 es
precision highp float;
layout(location=0) in vec2 position;
layout(location=1) in vec4 paint;
layout(location=2) in vec2 st;
uniform vec2 size;
out highp vec4 color;
out highp vec2 uv;
void main(){
    gl_Position=vec4(position*vec2(2.,-2.)/size+vec2(-1.,1.),0.,1.);
    uv=st;color=paint;
}
)";
static const char* const overlayFrag = R"(#version 300 es
precision highp float;
in vec4 color;
in vec2 uv;
uniform sampler2D font;
out vec4 outColor;
void main(){
    outColor=color;
    if(uv.x>=0.)outColor.a*=texture(font,uv).r;
}
)";
static GLuint program(const char* vs, const char* fs) {
    auto compile = [](GLenum type, const char* str) {
        GLuint id = glCreateShader(type);
        glShaderSource(id, 1, &str, nullptr);
        glCompileShader(id);
        GLint ok;
        glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char msg[2048]{};
            glGetShaderInfoLog(id, sizeof(msg), nullptr, msg);
            INFO("GLSL: %s", msg);
        }
        return id;
    };
    GLuint v = compile(GL_VERTEX_SHADER, vs), f = compile(GL_FRAGMENT_SHADER, fs);
    GLuint id = glCreateProgram();
    glAttachShader(id, v);
    glAttachShader(id, f);
    glLinkProgram(id);
    glDeleteShader(v);
    glDeleteShader(f);
    GLint ok;
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char msg[2048]{};
        glGetProgramInfoLog(id, sizeof(msg), nullptr, msg);
        INFO("GL: %s", msg);
        glDeleteProgram(id);
        return 0;
    }
    return id;
}
static void attr(GLuint index, GLint count, GLenum type, bool normalized, int step, size_t offset) {
    glVertexAttribPointer(index, count, type, normalized, step, reinterpret_cast<const void*>(offset));
    glEnableVertexAttribArray(index);
}
void Render::Batch::bind(const Mesh& m, bool dyn) {
    plain = m.indices.size();
    n = plain + m.texts.size();
    if (!n)
        return;
    if (!vao) {
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glGenBuffers(1, &ibo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
        attr(0, 3, GL_FLOAT, false, sizeof(Vert), 0);
        attr(1, 4, GL_UNSIGNED_BYTE, true, sizeof(Vert), offsetof(Vert, color));
        attr(2, 4, GL_BYTE, true, sizeof(Vert), offsetof(Vert, nx));
        attr(3, 2, GL_UNSIGNED_SHORT, true, sizeof(Vert), offsetof(Vert, u));
    } else {
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
    }
    GLenum how = dyn ? GL_STREAM_DRAW : GL_STATIC_DRAW;
    glBufferData(GL_ARRAY_BUFFER, m.vertices.size() * sizeof(Vert), m.vertices.data(), how);
    if (m.texts.empty())
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, n * sizeof(uint32_t), m.indices.data(), how);
    else {
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, n * sizeof(uint32_t), nullptr, how);
        glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, plain * sizeof(uint32_t), m.indices.data());
        glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, plain * sizeof(uint32_t), m.texts.size() * sizeof(uint32_t),
                        m.texts.data());
    }
}
void Render::Batch::range(int start, int count) const {
    if (count <= 0)
        return;
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT,
                   reinterpret_cast<const void*>(sizeof(uint32_t) * size_t(start)));
}
void Render::lightMap() {
    shadowRes = 0;
    int maxSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
    glGenFramebuffers(1, &mapBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, mapBuffer);
    glGenTextures(1, &map);
    glBindTexture(GL_TEXTURE_2D, map);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    for (int res : {2048, 1024, 1}) {
        if (res > maxSize)
            continue;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT16, res, res, 0, GL_DEPTH_COMPONENT,
                     GL_UNSIGNED_SHORT, nullptr);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, map, 0);
        GLenum none = GL_NONE;
        glDrawBuffers(1, &none);
        glReadBuffer(GL_NONE);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
            shadowRes = res;
            break;
        }
    }
    if (shadowRes < 2 || !shadow)
        shadowRes = 0;
}
// Las sombras son de la escena fija: se calculan al llegar y cuando quien juega se aleja del centro.
void Render::bake() {
    if (!shadowRes)
        return;
    GLint old = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &old);
    middle = focus;
    glBindFramebuffer(GL_FRAMEBUFFER, mapBuffer);
    {
        glUseProgram(shadow);
        glUniform2f(shadowMiddle, middle.x, middle.z);
        glViewport(0, 0, shadowRes, shadowRes);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LEQUAL);
        glDisable(GL_CULL_FACE);
        glDisable(GL_BLEND);
        glClearDepthf(1);
        glClear(GL_DEPTH_BUFFER_BIT);
        for (auto& part : parts)
            if (part.radius > 0 && std::max(fabsf(part.center.x - middle.x), fabsf(part.center.z - middle.z)) < 110 + part.radius)
                part.data.draw();
    }
    glBindFramebuffer(GL_FRAMEBUFFER, GLuint(old));
}
void Render::World::find() {
    vp = glGetUniformLocation(id, "vp");
    eye = glGetUniformLocation(id, "eye");
    dusk = glGetUniformLocation(id, "dusk");
    time = glGetUniformLocation(id, "time");
    inside = glGetUniformLocation(id, "inside");
    hasMap = glGetUniformLocation(id, "hasMap");
    lamp = glGetUniformLocation(id, "lamp");
    tone = glGetUniformLocation(id, "tone");
    middle = glGetUniformLocation(id, "middle");
    lit = glGetUniformLocation(id, "lit");
    glUseProgram(id);
    glUniform1i(glGetUniformLocation(id, "font"), 0);
    glUniform1i(glGetUniformLocation(id, "shadows"), 1);
}
// Reparte la escena en una rejilla común: se descarta mejor lo que no se ve y con pocas llamadas.
struct Chunks {
    static constexpr float size = 30;
    vector<std::pair<Mesh, bool>> list;
    std::map<std::pair<int, int>, size_t> where;
    void add(Mesh& m, bool backdrop) {
        if (m.indices.empty() && m.texts.empty())
            return;
        if (backdrop) {
            list.push_back({std::move(m), true});
            return;
        }
        vector<std::pair<size_t, uint32_t>> copied(m.vertices.size(), {SIZE_MAX, 0});
        auto share = [&](const vector<uint32_t>& from, bool text) {
            for (size_t i = 0; i + 2 < from.size(); i += 3) {
                const V3 c = (m.vertices[from[i]].p + m.vertices[from[i + 1]].p + m.vertices[from[i + 2]].p) * (1 / 3.f);
                const auto [it, fresh] = where.try_emplace({int(floorf(c.x / size + .5f)), int(floorf(c.z / size))}, list.size());
                if (fresh)
                    list.push_back({Mesh(), false});
                Mesh& to = list[it->second].first;
                for (int k = 0; k < 3; k++) {
                    auto& last = copied[from[i + size_t(k)]];
                    if (last.first != it->second) {
                        last = {it->second, uint32_t(to.vertices.size())};
                        to.vertices.push_back(m.vertices[from[i + size_t(k)]]);
                    }
                    (text ? to.texts : to.indices).push_back(last.second);
                }
            }
        };
        share(m.indices, false);
        share(m.texts, true);
        m.free();
    }
};
// Cambia de lugar: comparte los búferes y retira las piezas sobrantes del anterior.
void Render::reload(Scene& land) {
    GLint oldFbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &oldFbo);
    glActiveTexture(GL_TEXTURE0);
    Chunks grid;
    for (auto& piece : land.pieces)
        grid.add(piece.mesh, piece.extent <= 0);
    const auto& chunks = grid.list;
    for (size_t i = chunks.size(); i < parts.size(); ++i) {
        auto& b = parts[i].data;
        glDeleteBuffers(1, &b.vbo);
        glDeleteBuffers(1, &b.ibo);
        glDeleteVertexArrays(1, &b.vao);
    }
    parts.resize(chunks.size());
    for (size_t i = 0; i < chunks.size(); i++) {
        const Mesh& m = chunks[i].first;
        V3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
        for (const auto& v : m.vertices) {
            lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)};
            hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)};
        }
        parts[i].center = (lo + hi) * .5f;
        parts[i].half = (hi - lo) * .5f;
        parts[i].radius = chunks[i].second ? 0 : std::max(.1f, (hi - lo).len() * .5f);
        parts[i].data.bind(m);
    }
    land.pieces.clear();
    if (!inside) {
        if (!map)
            lightMap();
        bake();
    }
    glBindFramebuffer(GL_FRAMEBUFFER, oldFbo);
}
bool Render::init() {
    // Esta función se ejecuta una vez por contexto EGL.
    *this = Render();
    INFO("GL %s, %s", glGetString(GL_VERSION), glGetString(GL_RENDERER));
    full.id = program(worldVert, worldFrag);
    // La misma luz sin descartes: así la GPU rechaza por profundidad los píxeles tapados.
    string plainFrag = worldFrag;
    plainFrag.insert(plainFrag.find('\n') + 1, "#define SOLIDO 1\n");
    solid.id = program(worldVert, plainFrag.c_str());
    sky = program(skyVert, skyFrag);
    overlay = program(overlayVert, overlayFrag);
    shadow = program(shadowVert, shadowFrag);
    if (!full.id || !solid.id || !sky || !overlay)
        return false;
    shadowMiddle = glGetUniformLocation(shadow, "middle");
    full.find();
    solid.find();
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glDisable(GL_DITHER);
    vector<uint8_t> bytes(2048 * 1024);
    unsigned long n = bytes.size();
    if (uncompress(bytes.data(), &n, font_start, (uintptr_t)font_end - (uintptr_t)font_start) != Z_OK)
        return false;
    glActiveTexture(GL_TEXTURE0);
    glGenTextures(1, &atlas);
    glBindTexture(GL_TEXTURE_2D, atlas);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 2048, 1024, 0, GL_RED, GL_UNSIGNED_BYTE, bytes.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glGenerateMipmap(GL_TEXTURE_2D);
    glGenVertexArrays(1, &hudVao);
    glBindVertexArray(hudVao);
    glGenBuffers(1, &hudVbo);
    glBindBuffer(GL_ARRAY_BUFFER, hudVbo);
    attr(0, 2, GL_FLOAT, false, sizeof(Pixel), 0);
    attr(1, 4, GL_UNSIGNED_BYTE, true, sizeof(Pixel), offsetof(Pixel, color));
    attr(2, 2, GL_FLOAT, false, sizeof(Pixel), offsetof(Pixel, u));
    glUseProgram(overlay);
    glUniform1i(glGetUniformLocation(overlay, "font"), 0);
    glBindVertexArray(0);
    return true;
}
static void uniform3(GLuint prog, const char* key, V3 value) {
    glUniform3f(glGetUniformLocation(prog, key), value.x, value.y, value.z);
}
void Render::frame(Camera cam, Screen s, const Mesh& m, const Mesh& shadows, const Mesh& glows,
                   const Canvas& ui, float time) {
    cam.aspect = s.w / s.h;
    if (!inside && (focus - middle).len() > 34)
        bake();
    glViewport(0, 0, s.width, s.height);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    V3 f = cam.front(), r = cam.right(), up = cross(r, f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CCW);
    auto projection = Mat::perspective(cam.tangent(), cam.aspect);
    projection.v[8] = -cam.offset;
    Mat vp = projection * Mat::view(cam.p, f);
    float place[lampCount * 4], tone[lampCount * 3]{};
    std::fill(std::begin(place), std::end(place), 1.f);
    int lit = 0;
    for (const auto& l : lamps) {
        if (l.power < .004f)
            continue;
        const int i = lit++;
        const float v[] = {l.p.x, l.p.y, l.p.z, std::max(.1f, l.radius)};
        const float c[] = {red(l.color) / 255 * l.power, green(l.color) / 255 * l.power,
                           blue(l.color) / 255 * l.power};
        std::copy(v, v + 4, place + i * 4);
        std::copy(c, c + 3, tone + i * 3);
    }
    for (const World* p : {&full, &solid}) {
        glUseProgram(p->id);
        glUniformMatrix4fv(p->vp, 1, GL_FALSE, vp.v);
        glUniform3f(p->eye, cam.p.x, cam.p.y, cam.p.z);
        glUniform1f(p->dusk, dusk);
        glUniform1f(p->time, time);
        glUniform1f(p->inside, inside ? 1 : 0);
        glUniform1f(p->hasMap, shadowRes && !inside ? 1 : 0);
        glUniform2f(p->middle, middle.x, middle.z);
        glUniform1i(p->lit, lit);
        glUniform4fv(p->lamp, lampCount, place);
        glUniform3fv(p->tone, lampCount, tone);
    }
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, map);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, atlas);
    // «solid» ha quedado activo: primero todo lo opaco y después los rótulos.
    const float tall = cam.tangent(), wide = tall * cam.aspect;
    const V3 sides[] = {(f * (wide * (1 + cam.offset)) + r).unit(), (f * (wide * (1 - cam.offset)) - r).unit(), (f * tall + up).unit(), (f * tall - up).unit()};
    vector<std::pair<float, const Batch*>> visible;
    drawnTriangles = drawnParts = 0;
    for (auto& b : parts) {
        const V3 delta = b.center - cam.p;
        auto ahead = [&](V3 n) { return dot(delta, n) > -(fabsf(n.x) * b.half.x + fabsf(n.y) * b.half.y + fabsf(n.z) * b.half.z); };
        bool seen = b.radius <= 0 || ahead(f);
        for (int i = 0; seen && b.radius > 0 && i < 4; i++)
            seen = ahead(sides[i]);
        if (seen)
            visible.push_back({b.radius > 0 ? delta.len() - b.radius : 1e6f, &b.data});
    }
    // De cerca a lejos: lo tapado se descarta antes de calcular su color.
    std::sort(visible.begin(), visible.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (const auto& item : visible) {
        const Batch* data = item.second;
        data->range(0, data->plain);
        drawnTriangles += data->n / 3;
        drawnParts++;
    }
    glUseProgram(full.id);
    for (const auto& item : visible)
        item.second->range(item.second->plain, item.second->n - item.second->plain);
    moving.bind(m, true);
    moving.draw();
    // El cielo, solo donde no ha quedado nada delante.
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glUseProgram(sky);
    uniform3(sky, "forward", f - r * (cam.offset * cam.aspect * cam.tangent()));
    uniform3(sky, "side", r * (cam.aspect * cam.tangent()));
    uniform3(sky, "up", up * cam.tangent());
    glUniform1f(glGetUniformLocation(sky, "dusk"), dusk);
    glUniform1f(glGetUniformLocation(sky, "time"), time);
    glBindVertexArray(0);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glEnable(GL_CULL_FACE);
    glUseProgram(full.id);
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    shades.bind(shadows, true);
    shades.draw();
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ZERO, GL_ONE);
    shine.bind(glows, true);
    shine.draw();
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);
    glDisable(GL_DEPTH_TEST);
    if (!ui.points.empty()) {
        glUseProgram(overlay);
        glUniform2f(glGetUniformLocation(overlay, "size"), s.w, s.h);
        glBindVertexArray(hudVao);
        glBindBuffer(GL_ARRAY_BUFFER, hudVbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(Pixel) * ui.points.size(), ui.points.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, ui.points.size());
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}
} // namespace magos
