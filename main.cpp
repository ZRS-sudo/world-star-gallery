#define NOMINMAX
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <array>
#include <utility>
#include <iomanip>
#include <windows.h>
#include <wincodec.h>
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

struct Vec3 { float x, y, z; };
Vec3 add(Vec3 a, Vec3 b) { return { a.x + b.x,a.y + b.y,a.z + b.z }; }
Vec3 sub(Vec3 a, Vec3 b) { return { a.x - b.x,a.y - b.y,a.z - b.z }; }
Vec3 mul(Vec3 a, float s) { return { a.x * s,a.y * s,a.z * s }; }
float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 cross(Vec3 a, Vec3 b) { return { a.y * b.z - a.z * b.y,a.z * b.x - a.x * b.z,a.x * b.y - a.y * b.x }; }
Vec3 norm(Vec3 v) { float n = std::sqrt(dot(v, v)); return n > 0 ? mul(v, 1.0f / n) : Vec3{ 0,0,0 }; }

struct Mat4 { float m[16] = {}; };
Mat4 multiply(Mat4 a, Mat4 b) {
    Mat4 r;
    for (int c = 0; c < 4; c++) for (int row = 0; row < 4; row++)
        for (int k = 0; k < 4; k++) r.m[c * 4 + row] += a.m[k * 4 + row] * b.m[c * 4 + k];
    return r;
}
Mat4 model(float x, float y, float z, float sx, float sy, float sz) {
    Mat4 r;
    r.m[0] = sx; r.m[5] = sy; r.m[10] = sz; r.m[15] = 1;
    r.m[12] = x; r.m[13] = y; r.m[14] = z;
    return r;
}
// Compose a side character's model matrix around its geometric centre,
// keeping the feet at the same display-platform height after rotation.
Mat4 galleryYawFittedModel(const Vec3& bbMin, const Vec3& bbMax,
                          float exhibitX, float exhibitZ, float scale, float yawDegrees, float platformTopY = 0.305f) {
    const float radians = yawDegrees * 3.14159265358979323846f / 180.0f;
    const float c = std::cos(radians), s = std::sin(radians);
    const float centreX = (bbMin.x + bbMax.x) * 0.5f;
    const float centreZ = (bbMin.z + bbMax.z) * 0.5f;
    Mat4 result = {};
    result.m[0] = c * scale;  result.m[2] = -s * scale;
    result.m[5] = scale;
    result.m[8] = s * scale;  result.m[10] = c * scale;
    result.m[12] = exhibitX - scale * (c * centreX + s * centreZ);
    result.m[13] = platformTopY - bbMin.y * scale;
    result.m[14] = exhibitZ - scale * (-s * centreX + c * centreZ);
    result.m[15] = 1.0f;
    return result;
}
void galleryYawNormalMatrix(float yawDegrees, float outNormal[9]) {
    const float rad = yawDegrees * 3.14159265358979323846f / 180.0f;
    const float c = std::cos(rad), s = std::sin(rad);
    // 3x3 column major, consistent with OpenGL.
    outNormal[0]=c; outNormal[1]=0; outNormal[2]=-s;
    outNormal[3]=0; outNormal[4]=1; outNormal[5]=0;
    outNormal[6]=s; outNormal[7]=0; outNormal[8]=c;
}
Mat4 perspective(float fov, float aspect, float nearZ, float farZ) {
    float f = 1.0f / std::tan(fov * 0.5f);
    Mat4 r;
    r.m[0] = f / aspect; r.m[5] = f;
    r.m[10] = (farZ + nearZ) / (nearZ - farZ);
    r.m[11] = -1.0f;
    r.m[14] = (2.0f * farZ * nearZ) / (nearZ - farZ);
    return r;
}
Mat4 lookAt(Vec3 eye, Vec3 target) {
    Vec3 f = norm(sub(target, eye)), up = { 0,1,0 };
    Vec3 s = norm(cross(f, up)), u = cross(s, f);
    Mat4 r;
    r.m[0] = s.x; r.m[4] = s.y; r.m[8] = s.z;
    r.m[1] = u.x; r.m[5] = u.y; r.m[9] = u.z;
    r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
    r.m[12] = -dot(s, eye); r.m[13] = -dot(u, eye); r.m[14] = dot(f, eye);
    r.m[15] = 1;
    return r;
}

Vec3 cameraPos = { 0,1.65f,4.8f };
float yaw = -90.0f, pitch = -5.0f;
double lastX = 640, lastY = 360;
bool firstMouse = true;
Vec3 front() {
    float y = yaw * 3.14159265f / 180.0f, p = pitch * 3.14159265f / 180.0f;
    return norm({ std::cos(y) * std::cos(p),std::sin(p),std::sin(y) * std::cos(p) });
}
void mouse(GLFWwindow*, double x, double y) {
    if (firstMouse) { lastX = x; lastY = y; firstMouse = false; }
    yaw += float(x - lastX) * 0.10f;
    pitch += float(lastY - y) * 0.10f;
    lastX = x; lastY = y;
    if (pitch > 85)pitch = 85;
    if (pitch < -85)pitch = -85;
}
// Camera movement lives in a separate header for easier later expansion.
#include "GalleryCamera.h"


GLuint shader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr); glCompileShader(s);
    GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char msg[1024]; glGetShaderInfoLog(s, 1024, nullptr, msg); std::cerr << msg << "\n"; }
    return s;
}
const char* VS = R"(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aUV;
layout(location=2) in vec3 aNormal;
out vec2 vUV;
out vec3 vNormal;
out vec3 vWorldPos;
uniform mat4 uMVP;
uniform mat4 uModel;
uniform mat3 uNormalRotation;
void main(){vUV=aUV;vNormal=normalize(uNormalRotation*aNormal);vWorldPos=(uModel*vec4(aPos,1.0)).xyz;gl_Position=uMVP*vec4(aPos,1.0);}
)";
const char* FS = R"(
#version 330 core
out vec4 FragColor;
in vec2 vUV;
in vec3 vNormal;
in vec3 vWorldPos;
uniform vec3 uColor;
uniform vec3 uCameraPos;
uniform sampler2D uTexture;
uniform int uTextured;
uniform int uRoom;
uniform int uLightMode;
uniform int uThirdCharacter; // Pyrois-only material preview
uniform int uSamFire;
uniform vec3 uSamChestLight;
uniform vec3 uSamFootLight;
uniform float uSamFireRadius;
uniform float uSamFireTime;
uniform vec3 uSamFireTint;
uniform int uStageEffect;
uniform int uAtmosphere;
uniform float uGalleryTime;
uniform int uFocusExhibit;
uniform int uMuseumLighting;
uniform float uCharacterExposure;
uniform float uCharacterContrast;
uniform int uCharacterIndex;
uniform int uRimEnabled;
uniform int uSundial;
uniform vec3 uSunDirection;
uniform vec3 uSunColor;
uniform float uCastShadowStrength;
uniform int uReflectionEnabled;
uniform int uReflectionPass;
uniform sampler2D uReflectionMap;
uniform vec2 uReflectionViewport;
uniform float uReflectionPlane;
uniform int uSideLights;
uniform vec2 uExhibitXZ[5];
vec3 exhibitTint(int i){
    if(i==1)return vec3(.76,.86,1.0);
    if(i==2)return vec3(1.0,.83,.72);
    if(i==3)return vec3(.80,.92,1.0);
    if(i==4)return vec3(1.0,.78,.86);
    return vec3(1.0,.93,.85);
}
int closestExhibit(vec2 pos){
    int best=0;float dist=length(pos-uExhibitXZ[0]);
    for(int i=1;i<5;i++){if(uSideLights==0)break;float d=length(pos-uExhibitXZ[i]);if(d<dist){dist=d;best=i;}}
    return best;
}
uniform int uShadowEnabled;
uniform sampler2D uShadowMap;
uniform mat4 uLightVP;
float galleryShadow(float bias){
    if(uShadowEnabled==0)return 0.0;
    vec4 clip=uLightVP*vec4(vWorldPos,1.0);
    vec3 q=clip.xyz/clip.w*0.5+0.5;
    if(any(lessThan(q,vec3(0.0)))||any(greaterThan(q,vec3(1.0))))return 0.0;
    vec2 texel=1.0/vec2(textureSize(uShadowMap,0));
    float occluded=0.0;
    for(int y=-2;y<=2;y++)for(int x=-2;x<=2;x++){
        float d=texture(uShadowMap,q.xy+vec2(x,y)*texel).r;
        occluded+=q.z-bias>d?1.0:0.0;
    }
    return occluded/25.0;
}
float rand2(vec2 p){p=fract(p*vec2(123.34,456.21));p+=dot(p,p+45.32);return fract(p.x*p.y);}
float lineCircle(vec2 uv,float rad,float thickness){return 1.0-smoothstep(thickness,thickness+0.006,abs(length(uv)-rad));}
// World-space material detail: filtered noise avoids texture stretching and aliasing.
float galleryNoise(vec2 p){
    vec2 i=floor(p), f=fract(p); f=f*f*(3.0-2.0*f);
    return mix(mix(rand2(i),rand2(i+vec2(1,0)),f.x),mix(rand2(i+vec2(0,1)),rand2(i+vec2(1,1)),f.x),f.y);
}
float galleryRing(float r,float radius,float width){
    float aa=max(fwidth(r),0.0007);
    return 1.0-smoothstep(width,width+aa,abs(r-radius));
}
vec3 galleryEnergyTint(int i){
    if(i==1)return vec3(.38,.72,1.0);
    if(i==2)return vec3(1.0,.32,.14);
    if(i==3)return vec3(.25,.81,.95);
    if(i==4)return vec3(1.0,.34,.63);
    return vec3(.90,.62,1.0);
}
void main(){
    if(uReflectionPass==1 && vWorldPos.y<uReflectionPlane)discard;
    if (uRoom == 1) {
        // Selective emissive materials, preserved in HDR before bloom extraction.
        vec3 baseColor = (uTextured == 1) ? texture(uTexture, vUV).rgb : uColor;
        // Material-specific procedural detailing uses stage geometry instead of stretched OBJ UVs.
        if(uStageEffect==1){
            // Cylindrical backdrop: world-height and polar angle give uniform star spacing.
            float theta=atan(vWorldPos.z,vWorldPos.x);
            vec2 q=vec2((theta+3.14159265)/6.2831853*180.0, vWorldPos.y*22.0);
            vec2 id=floor(q), local=fract(q)-0.5;
            float seed=rand2(id);
            float star=(seed>0.982)?(1.0-smoothstep(0.018,0.10,length(local))):0.0;
            float tiny=(seed>0.90)?(1.0-smoothstep(0.01,0.045,length(local)))*0.28:0.0;
            baseColor=vec3(0.024,0.009,0.055)+vec3(0.37,0.19,0.57)*tiny+vec3(1.20,0.67,1.55)*star;
            if(uAtmosphere==1){
                // Fixed star positions; only brightness and broad nebula vary over time.
                vec2 offset=vec2(rand2(id+17.0),rand2(id+41.0))*.58-.29;
                float r=length(local-offset);
                float aa=clamp(fwidth(r),.012,.13);
                float point=1.0-smoothstep(.025,.045+aa,r);
                float fine=step(.89,seed)*point*.26;
                float bright=step(.982,seed)*exp(-r*r*46.0);
                float pulse=.70+.30*sin(uGalleryTime*(.75+seed*.95)+seed*61.0);
                // Periodic around the curtain; no seam or fast moving streaks.
                vec2 neb=vec2(cos(theta),sin(theta))*2.5+vec2(0.0,vWorldPos.y*.36);
                float cloud=galleryNoise(neb+vec2(.015*uGalleryTime,0.0));
                float band=exp(-pow((vWorldPos.y-1.45-.42*sin(theta*2.0+.055*uGalleryTime))/.83,2.0));
                baseColor=vec3(.015,.006,.035)+vec3(.080,.026,.13)*cloud*band
                         +vec3(.32,.29,.63)*fine+vec3(.91,.78,1.48)*bright*pulse;
            }
        }
        if(uStageEffect==2){
            // Large overhead screen: concentric celestial glyph on horizontal XZ plane.
            vec2 uv=vWorldPos.xz/2.25; // stage model is uniformly scaled by 0.10
            float r=length(uv);
            float ring=lineCircle(uv,0.72,0.010)+lineCircle(uv,0.52,0.008)+lineCircle(uv,0.23,0.007);
            float a=atan(uv.y,uv.x);
            float spokes=(1.0-smoothstep(0.0,0.035,abs(sin(a*6.0))))*step(0.23,r)*step(r,0.71);
            float stars=(1.0-smoothstep(0.015,0.075,length(fract(uv*7.0)-0.5)))*0.25;
            float g=clamp(ring+spokes*0.8+stars,0.0,1.0);
            baseColor=mix(vec3(0.105,0.055,0.17),vec3(1.15,0.67,1.38),g);
            if(uAtmosphere==1){
                float scan=.62+.38*sin(a*3.0-uGalleryTime*.55);
                float orbit=galleryRing(r,.62,.005)*smoothstep(.45,.85,cos(a*4.0-uGalleryTime*.42));
                float tick=galleryRing(r,.82,.008)*smoothstep(.92,.99,cos(a*24.0));
                baseColor=vec3(.048,.021,.085)+vec3(.72,.40,1.10)*g*scan
                         +vec3(.42,.52,1.05)*orbit+vec3(.66,.44,.17)*tick;
            }
        }
        // Texture colours remain visible. Bloom emphasis stays with the trim / lamps.
        float gold = step(.67,uColor.r)*step(.35,uColor.g)*(1.0-step(.46,uColor.b));
        float violet = step(.48,uColor.b)*step(.25,uColor.r)*step(uColor.g,uColor.b);
        float emissive = max(gold*.82,violet*.24);
        if(uStageEffect==1||uStageEffect==2) emissive=0.0;
        // Shadow receivers: the platforms and stage, not procedural sky or roof glyphs.
        bool solidStage=(uStageEffect!=1&&uStageEffect!=2);
        float shadow=solidStage?galleryShadow(0.00065)*uCastShadowStrength:0.0;
        vec3 room=baseColor*(1.0+emissive);
        if(uMuseumLighting==1 && solidStage){
            // Soft localized pools on the stage and podiums, not on the star backdrop.
            int ex=closestExhibit(vWorldPos.xz);
            float d=length(vWorldPos.xz-uExhibitXZ[ex]);
            float pool=1.0-smoothstep(ex==0?.30:.18,ex==0?1.25:.85,d);
            pool*=1.0-smoothstep(.32,.65,vWorldPos.y);
            room=room*(.72+.28*max(gold,violet)) + baseColor*exhibitTint(ex)*pool*.44;
        }
        vec3 accent=vec3(0.0);
        if(uAtmosphere==1 && (uStageEffect==3 || uStageEffect==4)){
            // Only horizontal surfaces receive the new ground material and light rings.
            vec3 face=cross(dFdx(vWorldPos),dFdy(vWorldPos));
            float horizontal=abs(face.y)/max(length(face),1e-9);
            if(horizontal>.85){
                vec2 q=vWorldPos.xz;
                int ex=closestExhibit(q);
                vec2 delta=q-uExhibitXZ[ex];
                float d=length(delta);
                vec3 tint=galleryEnergyTint(ex);
                float focused=(uFocusExhibit==ex+1)?1.0:.72;
                if(uStageEffect==3){
                    // Satin-polished stone: subtle mottling, fine grain and broad light pools.
                    float n=galleryNoise(q*3.2)*.65+galleryNoise(q*11.0)*.35;
                    float vein=1.0-smoothstep(.018,.075,abs(sin(q.x*2.9+q.y*1.7+galleryNoise(q*1.4)*3.2)));
                    vec3 stone=mix(vec3(.065,.045,.10),vec3(.18,.13,.24),n);
                    stone+=vec3(.025,.019,.036)*vein;
                    room=mix(room,stone,.62);
                    float pool=exp(-d*d/(ex==0?1.30:.72));
                    room+=tint*pool*(.06+.075*focused);
                    // A narrow view-dependent sheen, not a fake mirror reflection.
                    vec3 eye=normalize(uCameraPos-vWorldPos);
                    float sheen=pow(max(0.0,1.0-abs(eye.y)),3.0);
                    room+=tint*pool*sheen*.04;
                }else if(abs(vWorldPos.y-(ex==0?.285:.3005))<.009){
                    // Procedural inlaid light, drawn on the actual podium top with no extra plane.
                    float r0=(ex==0?.405:.438);
                    float a=atan(delta.y,delta.x);
                    float ring=galleryRing(d,r0,.006);
                    float inner=galleryRing(d,r0-.043,.003);
                    float dash=smoothstep(.06,.48,cos(a*12.0-uGalleryTime*.85));
                    float pulse=.76+.24*sin(uGalleryTime*1.4+float(ex));
                    room=mix(room,room*.70+vec3(.030,.020,.050),.42);
                    accent=tint*(ring*(.78+.65*dash)+inner*.26)*focused*pulse;
                    accent+=tint*exp(-pow((d-r0)/.038,2.0))*.055;
                }
            }
        }
        // Actual mirrored character render, sampled only on the original ground plane.
        // The raised platforms and stage have different heights and remain non-mirrored.
        if(uReflectionEnabled==1 && uStageEffect==3 && abs(vWorldPos.y-uReflectionPlane)<.007){
            vec3 face=cross(dFdx(vWorldPos),dFdy(vWorldPos));
            if(abs(face.y)/max(length(face),1e-9)>.92 && uCameraPos.y>uReflectionPlane){
                vec2 uv=gl_FragCoord.xy/max(uReflectionViewport,vec2(1.0));
                vec2 texel=1.0/vec2(textureSize(uReflectionMap,0));
                // Five-tap roughness filter; RGB is coverage-premultiplied by the clear colour.
                vec4 mirror=texture(uReflectionMap,uv)*.40;
                mirror+=.15*(texture(uReflectionMap,uv+vec2(texel.x,0.0))+
                             texture(uReflectionMap,uv-vec2(texel.x,0.0))+
                             texture(uReflectionMap,uv+vec2(0.0,texel.y))+
                             texture(uReflectionMap,uv-vec2(0.0,texel.y)));
                float grazing=1.0-clamp(abs(normalize(uCameraPos-vWorldPos).y),0.0,1.0);
                float strength=.16+.20*pow(grazing,2.0);
                room=room*(1.0-strength*mirror.a)+mirror.rgb*strength;
            }
        }
        if(uSundial==1 && solidStage){
            // Derivative-based normal works on the procedural cubes and imported floor.
            vec3 fn=cross(dFdx(vWorldPos),dFdy(vWorldPos));
            fn=fn/max(length(fn),1e-9);
            if(fn.y<0.0)fn=-fn;
            float sun=max(dot(fn,uSunDirection),0.0);
            vec3 illumination=vec3(.42,.43,.49)+uSunColor*(.22+.82*sun);
            room*=mix(illumination,vec3(1.0),clamp(emissive*.45,0.0,.5));
        }
        FragColor = vec4(room*(1.0-0.62*shadow)+accent*(1.0-.28*shadow),1.0);return;
    }
    vec4 texel = uTextured == 1 ? texture(uTexture, vUV) : vec4(uColor, 1.0);
    // Keep original MMD cutout texture edges; do not draw transparent pixels as black.
    if (texel.a < 0.28) discard;
    vec3 albedo = texel.rgb;
    vec3 N = normalize(vNormal);
    vec3 V = normalize(uCameraPos - vWorldPos);
    // Thin feathers should receive two-sided lighting.
    if (!gl_FrontFacing) N = -N;
    vec3 K = uSundial==1?normalize(uSunDirection):normalize(vec3(-0.45, 0.82, 0.70));
    vec3 F = normalize(vec3(0.82, 0.33, 0.18));
    vec3 R = normalize(vec3(0.25, 0.65, -0.78));
    float nk = max(dot(N, K), 0.0);
    float nf = max(dot(N, F), 0.0);
    float nr = max(dot(N, R), 0.0);
    float rimMask = pow(1.0 - max(dot(N, V), 0.0), 3.0);
    float ndh = max(dot(N, normalize(K + V)), 0.0);
    vec3 rgb;
    if (uLightMode == 0) {
        // Game-inspired stylized shading: smooth stepped light bands, not dark gray wings.
        float bands = 0.16 + 0.31 * smoothstep(0.12, 0.29, nk)
                           + 0.19 * smoothstep(0.43, 0.66, nk);
        float softFill = 0.12 * smoothstep(0.02, 0.65, nf);
        vec3 light = vec3(0.38, 0.39, 0.43) + vec3(0.43, 0.41, 0.39) * bands
                   + vec3(0.83, 0.89, 1.0) * softFill;
        float rim = rimMask * smoothstep(0.07, 0.55, nr);
        vec3 edgeLight = vec3(0.095, 0.115, 0.18) * rim;
        float spec = pow(ndh, 75.0) * smoothstep(0.22, 0.48, nk);
        rgb = albedo * light + edgeLight + vec3(0.028, 0.026, 0.035) * spec;
    } else if (uLightMode == 1) {
        // Color reference: minimal light variation to retain pink hair / pastel texture detail.
        rgb = albedo * (vec3(0.84) + vec3(0.13) * nk);
    } else {
        // Soft museum lights: bright white costume, gentle shadows and feather separation.
        vec3 light = vec3(0.48, 0.49, 0.54)
                   + vec3(0.35, 0.33, 0.32) * nk
                   + vec3(0.10, 0.12, 0.15) * nf;
        float rim = rimMask * smoothstep(0.1, 0.65, nr);
        float spec = pow(ndh, 64.0) * nk;
        rgb = albedo * light + vec3(0.07, 0.085, 0.12) * rim
              + vec3(0.035) * spec;
    }
    // The PMX base maps are largely grayscale armour maps; a neutral museum fill
    // washed them out. Only for Pyrois, restore contrast in the base-map colours.
    // This is an OpenGL material approximation, NOT an MMD shader recreation.
    if (uThirdCharacter == 1) {
        vec3 faithfulBase = pow(clamp(albedo, vec3(0.0), vec3(1.0)), vec3(1.32));
        float directional = 0.42 + 0.47 * nk + 0.10 * nf;
        float fineRim = 0.035 * pow(1.0 - max(dot(N, V), 0.0), 3.0);
        rgb = faithfulBase * directional + vec3(fineRim * 0.82, fineRim * 0.88, fineRim);
    } else {
        // Original Remielle and penguin rendering is unchanged.
        rgb += albedo*vec3(.055,.045,.075);
    }
    // A gentle self-shadow layer; keep ambient fill and character colour.
    vec3 shadowDir=uSundial==1?K:normalize(vec3(-0.30,1.0,0.23));
    float shadow=galleryShadow(0.0011+0.0007*(1.0-abs(dot(N,shadowDir))));
    shadow=clamp(shadow*uCharacterContrast,0.0,1.35);
    rgb*=1.0-0.26*shadow;
    if(uMuseumLighting==1){
        // WIC supplies ordinary encoded color textures. Decode once before HDR tone mapping.
        vec3 linearBase=pow(clamp(albedo,0.0,1.0),vec3(2.2));
        int ex=closestExhibit(vWorldPos.xz);
        vec3 lamp=vec3(uExhibitXZ[ex].x-.28,2.35,uExhibitXZ[ex].y+.68);
        vec3 delta=lamp-vWorldPos;
        float nd=max(dot(N,normalize(delta)),0.0);
        float attenuation=1.0/(1.0+.19*dot(delta,delta));
        vec3 tint=mix(vec3(1.0),exhibitTint(ex),.48);
        float direct=0.0;
        if(uLightMode==0)direct=.32+.28*smoothstep(.14,.31,nk)+.30*smoothstep(.49,.68,nk);
        else direct=.25+.66*nk;
        vec3 lit=linearBase*(vec3(.26,.27,.30)+vec3(direct)*(1.0-.67*shadow)+tint*nd*attenuation*.42*(1.0-.32*shadow));
        lit+=linearBase*rimMask*nr*vec3(.09,.11,.18);
        if(uLightMode==1)lit=linearBase*(.75+.18*nk)*(1.0-.20*shadow);
        if(uAtmosphere==1 && uLightMode!=1){
            // Soft individual overhead spot, narrowed around the current exhibit.
            vec3 spotPos=vec3(uExhibitXZ[ex].x-.18,2.55,uExhibitXZ[ex].y+.38);
            vec3 fromLamp=vWorldPos-spotPos;
            vec3 spotAxis=normalize(vec3(.18,-1.65,-.38));
            float cone=smoothstep(.82,.96,dot(normalize(fromLamp),spotAxis));
            float facing=max(dot(N,normalize(-fromLamp)),0.0);
            float focus=(uFocusExhibit==ex+1)?1.0:.65;
            lit+=linearBase*mix(vec3(1.0),exhibitTint(ex),.35)*cone*facing*focus*.16*(1.0-.65*shadow);
        }
        rgb=lit;
    }
    if(uSundial==1){
        // The moving sun replaces the fixed key light; ambient museum fill remains.
        vec3 base=uMuseumLighting==1?pow(clamp(albedo,0.0,1.0),vec3(2.2)):albedo;
        float direct=nk;
        if(uLightMode==0)direct=.18*smoothstep(.03,.18,nk)+.42*smoothstep(.22,.45,nk)+.40*smoothstep(.52,.78,nk);
        if(uLightMode==2)direct=smoothstep(0.0,1.0,nk);
        float visibility=1.0-clamp(shadow*.78,0.0,.96);
        vec3 ambient=vec3(.28,.30,.35)+exhibitTint(uCharacterIndex)*.10*nf;
        float spec=pow(ndh,48.0)*nk*.10;
        float sunGain=1.10;
        if(uCharacterIndex==3){
            // Sam's armor needs more directional contrast than soft museum fill.
            // Do not modify its pose, textures, or emissive particle rendering.
            ambient=vec3(.16,.18,.22)+exhibitTint(3)*.055*nf;
            direct=mix(nk,direct,.35);
            sunGain=1.38;
            spec=pow(ndh,36.0)*nk*.16;
        }
        rgb=base*(ambient+uSunColor*direct*sunGain*visibility)+uSunColor*spec*visibility;
    }
    // Independent exposure and contrast, applied to the chosen model only.
    float tone=clamp(1.0+(uCharacterContrast-1.0)*(nk-.45)*1.25,.45,1.65);
    rgb*=uCharacterExposure*tone;
    if(uRimEnabled==1){
        // Keep edge illumination subtle and tied to each exhibit's own palette.
        vec3 rimDir=normalize(vec3(.35,.55,-.76));
        float edge=pow(1.0-clamp(dot(N,V),0.0,1.0),3.5)*smoothstep(.02,.65,dot(N,rimDir));
        float rimGain=(uSundial==1 && uCharacterIndex==3)?.10:.16;
        rgb+=mix(vec3(.70,.80,1.0),exhibitTint(uCharacterIndex),.60)*edge*rimGain;
    }
    if (uSamFire == 1) {
        // Local selected fire colour spills onto Sam only. The rest of the gallery is unchanged.
        vec3 dc=uSamChestLight-vWorldPos, df=uSamFootLight-vWorldPos;
        float r=max(uSamFireRadius,0.01);
        float c=exp(-dot(dc,dc)/(r*r*0.065));
        float f=exp(-dot(df,df)/(r*r*0.050));
        float flicker=0.86+0.14*sin(uSamFireTime*13.0);
        float diffuseC=0.42+0.58*max(dot(N,dc/max(length(dc),0.0001)),0.0);
        float diffuseF=0.42+0.58*max(dot(N,df/max(length(df),0.0001)),0.0);
        // Keep the flame itself unchanged; reduce only spill on the armor in sun mode.
        float spill=(uSundial==1 && uCharacterIndex==3)?.64:1.0;
        rgb+=albedo*uSamFireTint*(c*diffuseC+f*diffuseF)*flicker*spill;
    }
    FragColor = vec4(rgb,1.0);
}
)";
const float cube[] = {
-0.5f,-0.5f,-0.5f,  0.5f,-0.5f,-0.5f,  0.5f,0.5f,-0.5f,
 0.5f,0.5f,-0.5f, -0.5f,0.5f,-0.5f, -0.5f,-0.5f,-0.5f,
-0.5f,-0.5f,0.5f,  0.5f,-0.5f,0.5f,  0.5f,0.5f,0.5f,
 0.5f,0.5f,0.5f, -0.5f,0.5f,0.5f, -0.5f,-0.5f,0.5f,
-0.5f,0.5f,0.5f, -0.5f,0.5f,-0.5f, -0.5f,-0.5f,-0.5f,
-0.5f,-0.5f,-0.5f, -0.5f,-0.5f,0.5f, -0.5f,0.5f,0.5f,
 0.5f,0.5f,0.5f, 0.5f,0.5f,-0.5f, 0.5f,-0.5f,-0.5f,
 0.5f,-0.5f,-0.5f, 0.5f,-0.5f,0.5f, 0.5f,0.5f,0.5f,
-0.5f,-0.5f,-0.5f, 0.5f,-0.5f,-0.5f, 0.5f,-0.5f,0.5f,
 0.5f,-0.5f,0.5f, -0.5f,-0.5f,0.5f, -0.5f,-0.5f,-0.5f,
-0.5f,0.5f,-0.5f, 0.5f,0.5f,-0.5f, 0.5f,0.5f,0.5f,
 0.5f,0.5f,0.5f, -0.5f,0.5f,0.5f, -0.5f,0.5f,-0.5f
};

// A self-contained OBJ/MTL loader and PNG reader using Windows Imaging Component.
// No additional third-party model/image loading library is needed.
struct Vertex { float x, y, z, u, v, nx, ny, nz; };
struct MaterialPart {
    std::string name, image;
    std::vector<Vertex> vertices;
    GLuint vao = 0, vbo = 0, texture = 0;
};
std::vector<MaterialPart> parts;

std::string strip(const std::string& str) {
    size_t a = str.find_first_not_of(" \t\r\n");
    if (a == std::string::npos)return "";
    size_t b = str.find_last_not_of(" \t\r\n");
    return str.substr(a, b - a + 1);
}
std::wstring wide(const std::string& s) {
    if (s.empty())return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    if (n == 0)return L"";
    std::wstring out(n, L' ');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), out.data(), n);
    return out;
}
bool existsPath(const std::string& path) {
    DWORD a = GetFileAttributesW(wide(path).c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
std::string locateTexture(const std::string& folder, const std::string& original) {
    std::string img=original;
    std::replace(img.begin(),img.end(),'\\','/');
    auto basename=img.substr(img.find_last_of('/')==std::string::npos ? 0 : img.find_last_of('/')+1);
    std::vector<std::string> paths = { folder+img, folder+basename, folder+"tex/"+img, folder+"tex/"+basename };
    if (existsPath(img)) return img;
    for(const auto& path: paths) if(existsPath(path)) return path;
    return folder+img;
}
GLuint loadPNG(const std::string& path) {
    IWICImagingFactory* factory = nullptr;
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* converter = nullptr;
    GLuint tex = 0;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(&factory));
    if (SUCCEEDED(hr)) hr = factory->CreateDecoderFromFilename(wide(path).c_str(), nullptr,
        GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder);
    if (SUCCEEDED(hr)) hr = decoder->GetFrame(0, &frame);
    if (SUCCEEDED(hr)) hr = factory->CreateFormatConverter(&converter);
    if (SUCCEEDED(hr)) hr = converter->Initialize(frame, GUID_WICPixelFormat32bppRGBA,
        WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
    if (SUCCEEDED(hr)) {
        UINT w = 0, h = 0; converter->GetSize(&w, &h);
        if (w && h && w < 16384 && h < 16384) {
            std::vector<unsigned char> pixels(size_t(w) * h * 4);
            hr = converter->CopyPixels(nullptr, w * 4, (UINT)pixels.size(), pixels.data());
            if (SUCCEEDED(hr)) {
                glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
                glGenerateMipmap(GL_TEXTURE_2D);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            }
        }
    }
    if (!tex)std::cerr << "Could not load texture: " << path << "\n";
    if (converter)converter->Release(); if (frame)frame->Release();
    if (decoder)decoder->Release(); if (factory)factory->Release();
    return tex;
}
// Original Remielle PMX texture-to-material mapping (UTF-8).
static const std::map<std::string, std::string> originalRemielleTextures = {
    {"\xE4\xBA\x8C\xE9\x87\x8D", "\x74\x65\x78\x2F\xE9\xA2\x9C\x2E\x70\x6E\x67"},
    {"\xE4\xBD\x93\xE4\xB8\x8B", "\x74\x65\x78\x2F\xE4\xBD\x93\x32\x2E\x70\x6E\x67"},
    {"\xE5\x8F\x91", "\x74\x65\x78\x2F\xE5\x8F\x91\x2E\x70\x6E\x67"},
    {"\xE5\x8F\x91\x2B", "\x74\x65\x78\x2F\xE5\x8F\x91\x2B\x2E\x70\x6E\x67"},
    {"\xE5\x8F\x91\xE9\xA5\xB0", "\x74\x65\x78\x2F\xE4\xBD\x93\x32\x2E\x70\x6E\x67"},
    {"\xE5\x8F\x91\xE9\xA5\xB0\x2B", "\x74\x65\x78\x2F\xE4\xBD\x93\x32\xE9\x87\x91\xE5\xB1\x9E\x2B\x2E\x70\x6E\x67"},
    {"\xE5\x8F\x91\xE9\xA5\xB0\xE5\x90\x8E", "\x74\x65\x78\x2F\xE4\xBD\x93\x32\x2E\x70\x6E\x67"},
    {"\xE5\x8F\x91\xE9\xA5\xB0\xE5\x90\x8E\xE9\x87\x91\xE5\xB1\x9E", "\x74\x65\x78\x2F\xE4\xBD\x93\x32\x2E\x70\x6E\x67"},
    {"\xE5\x8F\x91\xE9\xA5\xB0\xE5\x90\x8E\xE9\x87\x91\xE5\xB1\x9E\x2B", "\x74\x65\x78\x2F\xE4\xBD\x93\x32\xE9\x87\x91\xE5\xB1\x9E\x2B\x2E\x70\x6E\x67"},
    {"\xE5\x8F\xA3\xE7\xBA\xBF", "\x74\x65\x78\x2F\xE9\xA2\x9C\x2E\x70\x6E\x67"},
    {"\xE5\x8F\xA3\xE8\x88\x8C", "\x74\x65\x78\x2F\xE9\xA2\x9C\x2E\x70\x6E\x67"},
    {"\xE6\x88\x92\xE6\x8C\x87", "\x74\x65\x78\x2F\xE4\xBD\x93\x2E\x70\x6E\x67"},
    {"\xE6\x88\x92\xE6\x8C\x87\x2B", "\x74\x65\x78\x2F\xE4\xBD\x93\x2E\x70\x6E\x67"},
    {"\xE6\x89\x8B", "\x74\x65\x78\x2F\xE4\xBD\x93\x2E\x70\x6E\x67"},
    {"\xE6\x89\x8B\x32", "\x74\x65\x78\x2F\xE8\x82\x8C\x2B\x2E\x70\x6E\x67"},
    {"\xE6\x8C\x87\xE7\x94\xB2", "\x74\x65\x78\x2F\xE4\xBD\x93\x2E\x70\x6E\x67"},
    {"\xE7\x9B\xAE", "\x74\x65\x78\x2F\xE9\xA2\x9C\x2E\x70\x6E\x67"},
    {"\xE7\x9B\xAE\xE5\x85\x89", "\x74\x65\x78\x2F\xE9\xA2\x9C\x2E\x70\x6E\x67"},
    {"\xE7\x9B\xAE\xE5\x85\x89\x32", "\x74\x65\x78\x2F\xE9\xA2\x9C\x2E\x70\x6E\x67"},
    {"\xE7\x9B\xAE\xE5\x85\x89\x33", "\x74\x65\x78\x2F\xE9\xA2\x9C\x2E\x70\x6E\x67"},
    {"\xE7\x9B\xAE\xE7\x99\xBD", "\x74\x65\x78\x2F\xE9\xA2\x9C\x2E\x70\x6E\x67"},
    {"\xE7\x9C\x89", "\x74\x65\x78\x2F\xE9\xA2\x9C\x2E\x70\x6E\x67"},
    {"\xE7\x9D\xAB", "\x74\x65\x78\x2F\xE9\xA2\x9C\x2E\x70\x6E\x67"},
    {"\xE7\xBF\x85\xE8\x86\x80", "\x74\x65\x78\x2F\xE7\xBF\x85\xE8\x86\x80\x2E\x70\x6E\x67"},
    {"\xE8\x82\x8C", "\x74\x65\x78\x2F\xE4\xBD\x93\x2E\x70\x6E\x67"},
    {"\xE8\xA1\xA3", "\x74\x65\x78\x2F\xE4\xBD\x93\x2E\x70\x6E\x67"},
    {"\xE8\xA1\xA3\x32", "\x74\x65\x78\x2F\xE4\xBD\x93\x2E\x70\x6E\x67"},
    {"\xE8\xA1\xA3\x33", "\x74\x65\x78\x2F\xE4\xBD\x93\x2E\x70\x6E\x67"},
    {"\xE8\xA1\xA3\x34", "\x74\x65\x78\x2F\xE4\xBD\x93\x2E\x70\x6E\x67"},
    {"\xE8\xA1\xA3\xE5\x90\x8E\xE9\xA5\xB0", "\x74\x65\x78\x2F\xE4\xBD\x93\x2E\x70\x6E\x67"},
    {"\xE8\xA1\xA3\xE9\x87\x91\xE5\xB1\x9E", "\x74\x65\x78\x2F\xE4\xBD\x93\x2E\x70\x6E\x67"},
    {"\xE8\xA1\xA3\xE9\x87\x91\xE5\xB1\x9E\x2B", "\x74\x65\x78\x2F\xE4\xBD\x93\x2B\x2E\x70\x6E\x67"},
    {"\xE8\xA2\x96\xE5\xAD\x90", "\x74\x65\x78\x2F\xE4\xBD\x93\x32\x2E\x70\x6E\x67"},
    {"\xE8\xA2\x96\xE5\xAD\x90\xE9\x87\x91\xE5\xB1\x9E", "\x74\x65\x78\x2F\xE4\xBD\x93\x32\x2E\x70\x6E\x67"},
    {"\xE8\xA2\x96\xE5\xAD\x90\xE9\x87\x91\xE5\xB1\x9E\x2B", "\x74\x65\x78\x2F\xE4\xBD\x93\x32\xE9\x87\x91\xE5\xB1\x9E\x2B\x2E\x70\x6E\x67"},
    {"\xE8\xA2\x9C", "\x74\x65\x78\x2F\xE4\xBD\x93\x32\x2E\x70\x6E\x67"},
    {"\xE9\x9E\x8B", "\x74\x65\x78\x2F\xE4\xBD\x93\x32\x2E\x70\x6E\x67"},
    {"\xE9\x9E\x8B\x2B", "\x74\x65\x78\x2F\xE4\xBD\x93\x32\xE9\x87\x91\xE5\xB1\x9E\x2B\x2E\x70\x6E\x67"},
    {"\xE9\xA2\x9C", "\x74\x65\x78\x2F\xE9\xA2\x9C\x2E\x70\x6E\x67"},
    {"\xE9\xBD\xBF", "\x74\x65\x78\x2F\xE9\xA2\x9C\x2E\x70\x6E\x67"},
};

void loadMTL(const std::string& filename, std::map<std::string, std::string>& textures) {
    std::ifstream file(filename);
    if (!file) { std::cerr << "MTL not found: " << filename << "\n"; return; }
    std::string line, material;
    while (std::getline(file, line)) {
        line = strip(line);
        if (line.rfind("newmtl ", 0) == 0)material = strip(line.substr(7));
        else if (line.rfind("map_Kd ", 0) == 0 && !material.empty())
            textures[material] = strip(line.substr(7));
    }
}
struct Index { int v = 0, t = 0, n = 0; };
Index parseIndex(const std::string& token) {
    Index x; char slash;
    std::istringstream ss(token);
    ss >> x.v;
    if (ss.peek() == '/') {
        ss >> slash;
        if (ss.peek() != '/')ss >> x.t;
        if (ss.peek() == '/') { ss >> slash; ss >> x.n; }
    }
    return x;
}
int idx(int i, int count) { return i > 0 ? i - 1 : i < 0 ? count + i : -1; }
Vec3 objMin = { 1e30f,1e30f,1e30f }, objMax = { -1e30f,-1e30f,-1e30f };
bool loadOBJ(const std::string& folder, const std::string& filename, bool repairMissingNormals=false) {
    std::ifstream file(folder + filename);
    if (!file) { std::cerr << "OBJ not found: " << folder + filename << "\n"; return false; }
    std::vector<Vec3> positions, normals;
    std::vector<float> uv;
    std::map<std::string, std::string> textures;
    std::map<std::string, size_t> partIDs;
    std::map<std::string, std::vector<int>> sourcePositionIndices;
    std::string line, current = "default";
    auto part = [&]() -> MaterialPart& {
        auto it = partIDs.find(current);
        if (it == partIDs.end()) {
            size_t id = parts.size(); partIDs[current] = id;
            parts.push_back(MaterialPart()); parts.back().name = current;
            return parts.back();
        }
        return parts[it->second];
        };
    while (std::getline(file, line)) {
        if (line.rfind("v ", 0) == 0) {
            std::istringstream ss(line.substr(2)); Vec3 p; ss >> p.x >> p.y >> p.z;
            positions.push_back(p);
            objMin = { (std::min)(objMin.x,p.x),(std::min)(objMin.y,p.y),(std::min)(objMin.z,p.z) };
            objMax = { (std::max)(objMax.x,p.x),(std::max)(objMax.y,p.y),(std::max)(objMax.z,p.z) };
        }
        else if (line.rfind("vt ", 0) == 0) {
            std::istringstream ss(line.substr(3)); float u = 0, v = 0; ss >> u >> v;
            uv.push_back(u); uv.push_back(v);
        }
        else if (line.rfind("vn ", 0) == 0) {
            std::istringstream ss(line.substr(3)); Vec3 n; ss >> n.x >> n.y >> n.z;
            normals.push_back(n);
        }
        else if (line.rfind("mtllib ", 0) == 0) {
            loadMTL(folder + strip(line.substr(7)), textures);
        }
        else if (line.rfind("usemtl ", 0) == 0) { current = strip(line.substr(7)); }
        else if (line.rfind("f ", 0) == 0) {
            std::istringstream ss(line.substr(2)); std::string token;
            std::vector<Index> face;
            while (ss >> token)face.push_back(parseIndex(token));
            MaterialPart& p = part();
            for (size_t k = 1; k + 1 < face.size(); k++) {
                Index tri[3] = { face[0],face[k],face[k + 1] };
                if(repairMissingNormals){
                    bool valid=true;
                    for(const auto& corner:tri){
                        const int i=idx(corner.v,(int)positions.size());
                        if(i<0||i>=(int)positions.size())valid=false;
                    }
                    if(!valid)continue;
                }
                for (auto a : tri) {
                    Vertex v = {};
                    int i = idx(a.v, (int)positions.size());
                    if (i < 0 || i >= (int)positions.size())continue;
                    Vec3 pos = positions[i]; v.x = pos.x; v.y = pos.y; v.z = pos.z;
                    if(repairMissingNormals)sourcePositionIndices[p.name].push_back(i);
                    i = idx(a.t, (int)uv.size() / 2);
                    if (i >= 0 && i < (int)uv.size() / 2) { v.u = uv[i * 2]; v.v = 1.0f - uv[i * 2 + 1]; }
                    i = idx(a.n, (int)normals.size());
                    if (i >= 0 && i < (int)normals.size()) {
                        v.nx = normals[i].x; v.ny = normals[i].y; v.nz = normals[i].z;
                    }
                    p.vertices.push_back(v);
                }
            }
        }
    }
    // Some VRM-to-OBJ exporters omit all vn records. Rebuild smooth, area-weighted
    // normals using the original position indices, keeping authored normals intact.
    if(repairMissingNormals){
        std::vector<Vec3> accumulated(positions.size(),Vec3{0,0,0});
        for(const auto& p:parts){
            const auto it=sourcePositionIndices.find(p.name);
            if(it==sourcePositionIndices.end())continue;
            const auto& ids=it->second;
            for(size_t k=0;k+2<ids.size();k+=3){
                const Vec3 face=cross(sub(positions[ids[k+1]],positions[ids[k]]),
                                      sub(positions[ids[k+2]],positions[ids[k]]));
                for(int j=0;j<3;++j)accumulated[ids[k+j]]=add(accumulated[ids[k+j]],face);
            }
        }
        size_t repaired=0;
        for(auto& p:parts){
            const auto it=sourcePositionIndices.find(p.name);
            if(it==sourcePositionIndices.end())continue;
            const auto& ids=it->second;
            for(size_t k=0;k+2<ids.size();k+=3){
                const Vec3 face=cross(sub(positions[ids[k+1]],positions[ids[k]]),
                                      sub(positions[ids[k+2]],positions[ids[k]]));
                for(int j=0;j<3;++j){
                    Vertex& v=p.vertices[k+j];
                    const Vec3 original={v.nx,v.ny,v.nz};
                    if(dot(original,original)>1e-12f)continue;
                    Vec3 n=norm(accumulated[ids[k+j]]);
                    if(dot(n,n)<.5f)n=norm(face);
                    if(dot(n,n)<.5f)n={0,1,0};
                    v.nx=n.x;v.ny=n.y;v.nz=n.z;++repaired;
                }
            }
        }
        std::cout<<"Endministrator: rebuilt "<<repaired<<" missing corner normals.\n";
    }
    // OBJ material names and map paths use UTF-8; fill missing map_Kd values from the original PMX.
    int restoredMaps = 0;
    for (auto& p : parts) {
        if (textures.find(p.name) == textures.end()) {
            auto original = originalRemielleTextures.find(p.name);
            if (original != originalRemielleTextures.end()) {
                textures[p.name] = original->second;
                ++restoredMaps;
            }
        }
    }
    std::cout << "Original material texture mappings restored: " << restoredMaps << "\n";
    // GL objects and texture uploads must happen after the OpenGL context exists.
    for (auto& p : parts) {
        auto it = textures.find(p.name);
        if (it != textures.end()) {
            p.image = it->second;
            std::replace(p.image.begin(), p.image.end(), '\\', '/');
            const std::string resolved = locateTexture(folder, p.image);
            p.texture = loadPNG(resolved);
            std::cout << "Material: " << p.name << "  texture: " << resolved
                      << (p.texture ? "  [OK]" : "  [MISSING]") << "\n";
        }
        if (p.vertices.empty())continue;
        if(p.image.empty()) std::cout << "Material: " << p.name << "  [NO map_Kd in MTL]\n";
        glGenVertexArrays(1, &p.vao); glGenBuffers(1, &p.vbo);
        glBindVertexArray(p.vao); glBindBuffer(GL_ARRAY_BUFFER, p.vbo);
        glBufferData(GL_ARRAY_BUFFER, p.vertices.size() * sizeof(Vertex), p.vertices.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(5 * sizeof(float)));
        glEnableVertexAttribArray(2);
    }
    std::cout << "Loaded " << parts.size() << " parts of model.\n";
    return !parts.empty();
}


#include "WorldStarStage.h"
#include "GalleryExhibitLayout.h"

// All 24 proper axis-aligned orientations. Cycle in real time with N / B.
struct Orientation {
    std::array<int, 3> axis;  // output component reads input axis
    std::array<int, 3> sign;
};
std::vector<Orientation> makeOrientations() {
    std::vector<Orientation> out;
    std::array<int, 3> a = { 0, 1, 2 };
    do {
        int inversions = (a[0] > a[1]) + (a[0] > a[2]) + (a[1] > a[2]);
        int parity = inversions % 2 ? -1 : 1;
        for (int sx : {-1, 1}) for (int sy : {-1, 1}) for (int sz : {-1, 1}) {
            if (parity * sx * sy * sz == 1) out.push_back({ a, { sx, sy, sz } });
        }
    } while (std::next_permutation(a.begin(), a.end()));
    return out;
}
Mat4 orientationMatrix(const Orientation& o) {
    Mat4 r;
    r.m[15] = 1.0f;
    for (int row = 0; row < 3; ++row) r.m[o.axis[row] * 4 + row] = float(o.sign[row]);
    return r;
}
void orientedBounds(const Orientation& o, Vec3& lo, Vec3& hi) {
    float a[3] = { objMin.x, objMin.y, objMin.z };
    float b[3] = { objMax.x, objMax.y, objMax.z };
    float minOut[3], maxOut[3];
    for (int i = 0; i < 3; ++i) {
        minOut[i] = o.sign[i] == 1 ? a[o.axis[i]] : -b[o.axis[i]];
        maxOut[i] = o.sign[i] == 1 ? b[o.axis[i]] : -a[o.axis[i]];
    }
    lo = {minOut[0],minOut[1],minOut[2]};
    hi = {maxOut[0],maxOut[1],maxOut[2]};
}

#include "BloomPostProcess.h"
#include "GalleryTour.h"
#include "GallerySamPose.h"
#include "GallerySamThruster.h"
#include "GalleryShadow.h"
#include "GalleryPresentation.h"
#include "GalleryLightControls.h"
#include "GalleryReflection.h"
#include "GallerySundial.h"
#include "GalleryDisplay.h"
#include "GalleryCapture.h"

int main() {
    SetConsoleOutputCP(CP_UTF8); // Display UTF-8 Chinese names correctly in Windows Terminal.
    if (!glfwInit()) { std::cerr << "GLFW failed\n"; return 1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* w = glfwCreateWindow(1280, 720, "Game Character 3D Gallery - World Star", nullptr, nullptr);
    if (!w) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(w);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "GLAD failed\n"; glfwDestroyWindow(w); glfwTerminate(); return 1;
    }
    glfwSetInputMode(w, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(w, mouse);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    GLuint v = shader(GL_VERTEX_SHADER, VS), f = shader(GL_FRAGMENT_SHADER, FS);
    GLuint program = glCreateProgram();
    glAttachShader(program, v); glAttachShader(program, f); glLinkProgram(program);
    glDeleteShader(v); glDeleteShader(f);
    GalleryBloom bloom; bloom.init();
    GalleryShadow shadow; shadow.init();
    GalleryPresentation presentation; presentation.init();
    GalleryDisplay display; display.init();
    GalleryLightControls lightingControls;
    GallerySundial sundial;
    GalleryReflection reflection;
    GallerySamThruster samThruster;
    bool bloomEnabled=true, wasBloom=false;
    bool atmosphereEnabled=true, wasAtmosphere=false;
    bool wasLowerBloom=false, wasRaiseBloom=false;
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
    glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cube), cube, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    GLint mvpLoc = glGetUniformLocation(program, "uMVP");
    GLint modelLoc = glGetUniformLocation(program, "uModel");
    GLint cameraLoc = glGetUniformLocation(program, "uCameraPos");
    GLint lightModeLoc = glGetUniformLocation(program, "uLightMode");
    GLint colorLoc = glGetUniformLocation(program, "uColor");
    GLint texturedLoc = glGetUniformLocation(program, "uTextured");
    GLint roomLoc = glGetUniformLocation(program, "uRoom");
    GLint normalLoc = glGetUniformLocation(program, "uNormalRotation");
    GLint stageEffectLoc = glGetUniformLocation(program, "uStageEffect");
    GLint atmosphereLoc = glGetUniformLocation(program,"uAtmosphere");
    GLint galleryTimeLoc = glGetUniformLocation(program,"uGalleryTime");
    GLint focusExhibitLoc = glGetUniformLocation(program,"uFocusExhibit");
    GLint thirdCharacterLoc = glGetUniformLocation(program, "uThirdCharacter");
    const float identity3[9] = {1,0,0,0,1,0,0,0,1};
    glUseProgram(program); glUniform1i(glGetUniformLocation(program, "uTexture"), 0); glUniform1i(thirdCharacterLoc, 0);
    // Portable deployment: read assets beside CG.exe, not from the developer's D: drive.
    // Resolve the executable directory using Windows wide-character APIs (works with Chinese paths).
    wchar_t executablePath[32768] = {};
    DWORD executableLength = GetModuleFileNameW(nullptr, executablePath, 32768);
    if (executableLength == 0 || executableLength >= 32768) {
        std::cerr << "Failed to get executable directory.\n";
        return 1;
    }
    std::wstring executableDirectory(executablePath, executableLength);
    size_t separator = executableDirectory.find_last_of(L"\\/");
    if (separator == std::wstring::npos ||
        !SetCurrentDirectoryW(executableDirectory.substr(0, separator).c_str())) {
        std::cerr << "Failed to set working directory beside CG.exe.\n";
        return 1;
    }
    const std::string modelFolder = "./";
    bool loaded = loadOBJ(modelFolder, "Remielle_Final_pose.obj");
    // Load the second character into its own GPU/material collection.
    // Existing Remielle parts and orientation bounds are preserved.
    std::vector<MaterialPart> remielleParts = std::move(parts);
    const Vec3 remielleMin = objMin, remielleMax = objMax;
    parts = std::vector<MaterialPart>();
    objMin = {1e30f,1e30f,1e30f}; objMax = {-1e30f,-1e30f,-1e30f};
    const bool secondLoaded = loadOBJ(modelFolder + "second_character/", "Second_Character.obj", true);
    std::vector<MaterialPart> secondParts = std::move(parts);
    const Vec3 secondMin = objMin, secondMax = objMax;
    // Exhibit 3: Wandi - Blender exported OBJ with current pose baked into mesh.
    parts = std::vector<MaterialPart>();
    objMin = {1e30f,1e30f,1e30f}; objMax = {-1e30f,-1e30f,-1e30f};
    const bool thirdLoaded = loadOBJ(modelFolder + "third_character/", "Wandi_Character.obj");
    std::vector<MaterialPart> thirdParts = std::move(parts);
    const Vec3 thirdMin = objMin, thirdMax = objMax;
    // Exhibit 4: Sam (front-left), current Blender pose baked into OBJ.
    parts = std::vector<MaterialPart>();
    objMin = {1e30f,1e30f,1e30f}; objMax = {-1e30f,-1e30f,-1e30f};
    const bool fourthLoaded = loadOBJ(modelFolder + "fourth_character/", "Sam_Character.obj");
    std::vector<MaterialPart> fourthParts = std::move(parts);
    const Vec3 fourthMin = objMin, fourthMax = objMax;
    if (fourthLoaded) samThruster.init(fourthMin, fourthMax, fourthParts);
    // Exhibit 5: Doro (front-right), exported as static OBJ from doro.blend.
    parts = std::vector<MaterialPart>();
    objMin = {1e30f,1e30f,1e30f}; objMax = {-1e30f,-1e30f,-1e30f};
    const bool fifthLoaded = loadOBJ(modelFolder + "fifth_character/", "Doro_Character.obj");
    std::vector<MaterialPart> fifthParts = std::move(parts);
    const Vec3 fifthMin = objMin, fifthMax = objMax;
    parts = std::move(remielleParts);
    objMin = remielleMin; objMax = remielleMax;
    bool worldLoaded = loadWorldStar(modelFolder);
    initGalleryOctagons();
    const auto orientations = makeOrientations();
    int orientationID = 6; // Correct confirmed front-facing orientation (7 of 24).
    bool wasNext = false, wasPrev = false, wasLight = false;
    bool wasGallery = false;
    bool wasPlatforms = false;
    bool wasRoof = false;
    int lightMode = 0;
    float last = 0;
    GalleryAutoTour autoTour;
    const bool tourLoaded[5]={loaded,secondLoaded,thirdLoaded,fourthLoaded,fifthLoaded};
    while (!glfwWindowShouldClose(w)) {
        float now = float(glfwGetTime()), dt = std::min(now - last, 0.05f); last = now;
        keyboard(w, dt);
        galleryTourKeys(w);
        galleryCharacterRotationKeys(w);
        sundial.update(w,dt);
        samThruster.handleKeys(w);
        shadow.keys(w);
        presentation.keys(w);
        bool atmosphereDown=glfwGetKey(w,GLFW_KEY_F2)==GLFW_PRESS;
        if(atmosphereDown&&!wasAtmosphere)atmosphereEnabled=!atmosphereEnabled;
        wasAtmosphere=atmosphereDown;
        galleryWandiHeightKeys(w);
        bool nextDown = glfwGetKey(w, GLFW_KEY_N) == GLFW_PRESS;
        bool prevDown = glfwGetKey(w, GLFW_KEY_B) == GLFW_PRESS;
        if (nextDown && !wasNext) orientationID = (orientationID + 1) % int(orientations.size());
        if (prevDown && !wasPrev) orientationID = (orientationID + int(orientations.size()) - 1) % int(orientations.size());
        wasNext = nextDown; wasPrev = prevDown;
        bool galleryDown = glfwGetKey(w, GLFW_KEY_G) == GLFW_PRESS;
        if (galleryDown && !wasGallery) stageVisible = !stageVisible;
        wasGallery = galleryDown;
        bool platformsDown = glfwGetKey(w, GLFW_KEY_H) == GLFW_PRESS;
        if (platformsDown && !wasPlatforms) extraPlatformsVisible = !extraPlatformsVisible;
        wasPlatforms = platformsDown;
        bool roofDown=glfwGetKey(w,GLFW_KEY_T)==GLFW_PRESS;
        if(roofDown && !wasRoof)roofVisible=!roofVisible;
        wasRoof=roofDown;
        bool bloomDown=glfwGetKey(w,GLFW_KEY_P)==GLFW_PRESS;
        if(bloomDown && !wasBloom)bloomEnabled=!bloomEnabled;
        wasBloom=bloomDown;
        bool lowerBloom=glfwGetKey(w,GLFW_KEY_LEFT_BRACKET)==GLFW_PRESS;
        bool raiseBloom=glfwGetKey(w,GLFW_KEY_RIGHT_BRACKET)==GLFW_PRESS;
        if(lowerBloom && !wasLowerBloom)bloom.bloomStrength=std::max(0.0f,bloom.bloomStrength-0.05f);
        if(raiseBloom && !wasRaiseBloom)bloom.bloomStrength=std::min(1.5f,bloom.bloomStrength+0.05f);
        wasLowerBloom=lowerBloom;wasRaiseBloom=raiseBloom;
        bool lightDown = glfwGetKey(w, GLFW_KEY_L) == GLFW_PRESS;
        if(lightDown && !wasLight) lightMode = (lightMode + 1) % 3;
        wasLight = lightDown;
        autoTour.update(w,now,presentation.infoVisible,presentation.helpVisible,extraPlatformsVisible,tourLoaded);
        display.keys(w,autoTour);
        lightingControls.keys(w,selectedExhibit);
        std::string title = std::string("World Star Gallery V10.7 | TAB Light panel | E Entrance | X PNG | "+sundial.status()+" | "+lightingControls.status(selectedExhibit)+" | F3 Rim "+(lightingControls.rim?"ON":"OFF")+" | F4 Mirror "+(lightingControls.reflection?"ON":"OFF")+" | F2: Atmosphere " + std::string(atmosphereEnabled?"ON":"OFF") + " | F1: Help | F11: Tour " + std::string(autoTour.active?"ON":"OFF") + " | Exhibit ") + galleryTourLabel() + " | M: Fire " + std::string(samThruster.enabled ? "ON" : "OFF") + " | F6: " + samThruster.colorName() + " | F9: Shadow " + std::string(shadow.active()?"ON":"OFF") + " | F7: Labels " + std::string(presentation.labels?"ON":"OFF") + " | F8: Lighting " + std::string(presentation.lighting?"Museum":"Classic") + " | F10: Info " + std::string(presentation.infoVisible?"ON":"OFF") + " | 0-5: Focus | Orientation " + std::to_string(orientationID + 1)
            + "/24 | J/K: Yaw (except S.A.M) | U: Reset yaw | L: Toon / Original / Soft " + std::to_string(lightMode + 1) + "/3 | F: " + std::string(flyMode ? "Fly" : "Walk") + " | G: Stage " + std::string(stageVisible ? "ON" : "OFF") + " | H: Platforms " + std::string(extraPlatformsVisible ? "ON" : "OFF") + " | T: Roof " + std::string(roofVisible ? "ON" : "OFF") + " | P: Bloom " + std::string(bloomEnabled ? "ON" : "OFF") + " | [ ]: Strength " + std::to_string(int(bloom.bloomStrength*100+0.5f)) + "% | WASD Move | Space/Ctrl Height | Shift Fast | R Reset | V Top View | C Front View";
        if(selectedExhibit==4)title += " | S.A.M pose locked (-30 deg / 130%)";
        glfwSetWindowTitle(w, title.c_str());
        int width = 1280, height = 720;
        glfwGetFramebufferSize(w, &width, &height);
        if(width<1||height<1){glfwPollEvents();continue;}
        Mat4 proj = perspective(65.0f * 3.14159265f / 180.0f, float(width) / height, 0.05f, 250.0f);
        Mat4 view = lookAt(cameraPos, add(cameraPos, front()));
        Mat4 vp = multiply(proj, view);
        // Shared transforms for both the shadow and colour passes.
        Mat4 pm{}, mvp{}; float normalRotation[9]={};
        if (loaded) {
            const Orientation& ori = orientations[orientationID];
            Vec3 lo, hi; orientedBounds(ori, lo, hi);
            float dx = hi.x - lo.x, dy = hi.y - lo.y, dz = hi.z - lo.z;
            float scale = (std::min)({1.10f / (std::max)(dy, 0.001f),
                                      2.25f / (std::max)(dx, 0.001f),
                                      1.85f / (std::max)(dz, 0.001f)});
            Mat4 placement = model(-(lo.x + hi.x) * 0.5f * scale,
                                   0.29f - lo.y * scale,
                                   0.0f - (lo.z + hi.z) * 0.5f * scale,
                                   scale, scale, scale);
            pm = multiply(placement, orientationMatrix(ori));
            mvp = multiply(vp, pm);
            Mat4 rotation = orientationMatrix(ori);
            const float tempNormal[9] = { rotation.m[0],rotation.m[1],rotation.m[2],
                                        rotation.m[4],rotation.m[5],rotation.m[6],
                                        rotation.m[8],rotation.m[9],rotation.m[10] };
            std::copy(tempNormal,tempNormal+9,normalRotation);
        }
        Mat4 charModel{}, charMVP{}; float secondNormal[9]={};
        if (secondLoaded && extraPlatformsVisible) {
            const GalleryPlatformSpot& spot = kExhibitSpots[0]; // 2 = rear-left
            const float sx = (std::max)(secondMax.x - secondMin.x, 0.001f);
            const float sy = (std::max)(secondMax.y - secondMin.y, 0.001f);
            const float sz = (std::max)(secondMax.z - secondMin.z, 0.001f);
            const float characterScale = (std::min)({1.05f/sy, 1.02f/sx, 0.92f/sz});
            charModel = galleryYawFittedModel(secondMin, secondMax,
                 spot.x, spot.z, characterScale, exhibitYawDeg[0]);
            galleryYawNormalMatrix(exhibitYawDeg[0], secondNormal);
            charMVP = multiply(vp,charModel);
        }
        Mat4 thirdModel{}, thirdMVP{}; float thirdNormal[9]={};
        if (thirdLoaded && extraPlatformsVisible) {
            const GalleryPlatformSpot& spot = kExhibitSpots[1];
            const float spanX = (std::max)(thirdMax.x - thirdMin.x, 0.001f);
            const float spanY = (std::max)(thirdMax.y - thirdMin.y, 0.001f);
            const float spanZ = (std::max)(thirdMax.z - thirdMin.z, 0.001f);
            const float thirdScale = (std::min)({1.05f / spanY, 1.02f / spanX, 0.92f / spanZ});
            thirdModel = galleryYawFittedModel(thirdMin, thirdMax,
                 spot.x, spot.z, thirdScale, exhibitYawDeg[1], wandiPlatformTopY);
            galleryYawNormalMatrix(exhibitYawDeg[1], thirdNormal);
            thirdMVP = multiply(vp, thirdModel);
        }
        Mat4 samModel{}, samMVP{}; float samNormal[9]={};
        if (fourthLoaded && extraPlatformsVisible) {
            const GalleryPlatformSpot& spot = kExhibitSpots[2];
            const float spanX = (std::max)(fourthMax.x - fourthMin.x, 0.001f);
            const float spanY = (std::max)(fourthMax.y - fourthMin.y, 0.001f);
            const float spanZ = (std::max)(fourthMax.z - fourthMin.z, 0.001f);
            const float samBaseScale = (std::min)({1.05f / spanY, 1.02f / spanX, 0.92f / spanZ});
            const float samScale = samBaseScale * samScaleFactor;
            samModel = gallerySamThreeAxisModel(fourthMin, fourthMax,
                spot.x, spot.z, samScale, samYawDegrees,
                samPitchDegrees, samRollDegrees, 0.305f, samNormal);
            samMVP = multiply(vp, samModel);
        }
        Mat4 doroModel{}, doroMVP{}; float doroNormal[9]={};
        if (fifthLoaded && extraPlatformsVisible) {
            const GalleryPlatformSpot& spot = kExhibitSpots[3];
            const float spanX = (std::max)(fifthMax.x - fifthMin.x, 0.001f);
            const float spanY = (std::max)(fifthMax.y - fifthMin.y, 0.001f);
            const float spanZ = (std::max)(fifthMax.z - fifthMin.z, 0.001f);
            const float doroScale = (std::min)({1.00f / spanY, 0.90f / spanX, 0.90f / spanZ});
            doroModel = galleryYawFittedModel(fifthMin, fifthMax,
                spot.x, spot.z, doroScale, exhibitYawDeg[3]);
            galleryYawNormalMatrix(exhibitYawDeg[3], doroNormal);
            doroMVP = multiply(vp, doroModel);
        }
        shadow.setDirection(sundial.enabled?sundial.direction():Vec3{-.30f,1.f,.23f},sundial.enabled);
        if(shadow.active()){
            shadow.begin();
            if(loaded)shadow.draw(parts,pm);
            if(secondLoaded && extraPlatformsVisible)shadow.draw(secondParts,charModel);
            if(thirdLoaded && extraPlatformsVisible)shadow.draw(thirdParts,thirdModel);
            if(fourthLoaded && extraPlatformsVisible)shadow.draw(fourthParts,samModel);
            if(fifthLoaded && extraPlatformsVisible)shadow.draw(fifthParts,doroModel);
            shadow.end();
        }
        auto drawCharacter=[&](int index,const std::vector<MaterialPart>& pieces,const Mat4& m,const float* n,const Mat4& passVP){
            glUseProgram(program);
            glUniform1i(roomLoc,0);glUniform1i(stageEffectLoc,0);glUniform1i(thirdCharacterLoc,0);
            glUniform1i(glGetUniformLocation(program,"uSamFire"),0);
            lightingControls.bindCharacter(program,index);
            glUniformMatrix3fv(normalLoc,1,GL_FALSE,n);
            Mat4 mv=multiply(passVP,m);
            glUniformMatrix4fv(mvpLoc,1,GL_FALSE,mv.m);
            glUniformMatrix4fv(modelLoc,1,GL_FALSE,m.m);
            glUniform3f(colorLoc,.95f,index==0?.94f:.95f,index==0?.98f:.99f);
            if(index==3)samThruster.setArmorLighting(program,m,now);
            for(const auto& piece:pieces){
                if(!piece.vao)continue;
                glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,piece.texture);
                glUniform1i(texturedLoc,piece.texture?1:0);glBindVertexArray(piece.vao);
                glDrawArrays(GL_TRIANGLES,0,(GLsizei)piece.vertices.size());
            }
            glUniform1i(glGetUniformLocation(program,"uSamFire"),0);
        };
        auto drawCharacters=[&](const Mat4& passVP,bool fireParticles){
            if(loaded)drawCharacter(0,parts,pm,normalRotation,passVP);
            if(secondLoaded&&extraPlatformsVisible)drawCharacter(1,secondParts,charModel,secondNormal,passVP);
            if(thirdLoaded&&extraPlatformsVisible)drawCharacter(2,thirdParts,thirdModel,thirdNormal,passVP);
            if(fourthLoaded&&extraPlatformsVisible){
                drawCharacter(3,fourthParts,samModel,samNormal,passVP);
                if(fireParticles)samThruster.render(passVP,samModel,now);
            }
            if(fifthLoaded&&extraPlatformsVisible)drawCharacter(4,fifthParts,doroModel,doroNormal,passVP);
        };
        auto bindScene=[&](Vec3 eye){
            glUseProgram(program);shadow.bind(program);presentation.bindLighting(program,extraPlatformsVisible);
            lightingControls.bindGlobal(program);
            sundial.bind(program);
            glUniform1i(atmosphereLoc,atmosphereEnabled?1:0);
            glUniform1f(galleryTimeLoc,now);glUniform1i(focusExhibitLoc,selectedExhibit);
            glUniform3f(cameraLoc,eye.x,eye.y,eye.z);glUniform1i(lightModeLoc,lightMode);
        };
        bool mirrorReady=false;
        if(lightingControls.reflection&&worldLoaded&&stageVisible&&cameraPos.y>GalleryReflection::planeY&&reflection.begin(width,height)){
            bindScene({cameraPos.x,2*GalleryReflection::planeY-cameraPos.y,cameraPos.z});
            reflection.bind(program,false,width,height);
            glUniform1i(glGetUniformLocation(program,"uReflectionPass"),1);
            drawCharacters(reflection.reflectedVP(vp),false);
            reflection.end();mirrorReady=true;
        }
        bloom.begin(width,height);
        glClearColor(0.035f, 0.018f, 0.075f, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        bindScene(cameraPos);glBindVertexArray(vao);
        reflection.bind(program,mirrorReady,width,height);
        glUniform1i(glGetUniformLocation(program,"uReflectionPass"),0);
        glUniform1i(texturedLoc, 0);
        glUniform1i(roomLoc, 1);
        glUniform1i(stageEffectLoc, 0);
        glUniformMatrix3fv(normalLoc, 1, GL_FALSE, identity3);
        auto draw = [&](float x, float y, float z, float sx, float sy, float sz,
            float r, float g, float b) {
                Mat4 mvp = multiply(vp, model(x, y, z, sx, sy, sz));
                glUniformMatrix4fv(mvpLoc, 1, GL_FALSE, mvp.m);
                Mat4 objModel = model(x, y, z, sx, sy, sz);
                glUniformMatrix4fv(modelLoc, 1, GL_FALSE, objModel.m);
                glUniform1i(texturedLoc, 0);
                glUniform3f(colorLoc, r, g, b);
                glDrawArrays(GL_TRIANGLES, 0, 36);
            };
        // World Star replaces the old cube room. Render geometry at 10% Blender scale.
        if (worldLoaded && stageVisible) {
            drawWorldStar(vp,mvpLoc,modelLoc,colorLoc,texturedLoc,roomLoc,normalLoc,stageEffectLoc);
        }
        // Exhibit layout is built from geometry, without adding fake character models.
        glBindVertexArray(vao); glUniform1i(roomLoc, 1); glUniform1i(stageEffectLoc,4);
        glUniformMatrix3fv(normalLoc, 1, GL_FALSE, identity3);
        if (extraPlatformsVisible) drawGalleryExhibitPlatforms(vp,mvpLoc,modelLoc,colorLoc,texturedLoc,roomLoc,normalLoc,vao,draw);
        // Minimal central stand, in front of the original stage's center.
        glBindVertexArray(vao);glUniform1i(roomLoc,1);glUniformMatrix3fv(normalLoc,1,GL_FALSE,identity3);
        draw(0, 0.19f, 0, 1.10f, 0.12f, 1.10f, 0.18f, 0.12f, 0.27f);
        draw(0, 0.26f, 0, 1.02f, 0.05f, 1.02f, 0.75f, 0.56f, 0.85f);
        glUniform1i(stageEffectLoc,0);
        if(presentation.labels)draw(0,.310f,.565f,.72f,.132f,.020f,.74f,.48f,.19f);
        if(!loaded){
            glUniform1i(roomLoc,1);glUniformMatrix3fv(normalLoc,1,GL_FALSE,identity3);
            glBindVertexArray(vao);glUniform1i(texturedLoc,0);
            draw(0,1.30f,0,.55f,1.6f,.42f,.78f,.55f,.72f);
            draw(0,2.30f,0,.60f,.60f,.58f,.90f,.68f,.80f);
        }
        // Decorative entrance in the open aisle; no model transform changes.
        if(display.gate&&stageVisible){
            glBindVertexArray(vao);glUniform1i(roomLoc,1);glUniform1i(stageEffectLoc,0);glUniformMatrix3fv(normalLoc,1,GL_FALSE,identity3);
            for(float x:{-1.47f,1.47f}){
                draw(x,1.24f,4.4f,.12f,2.48f,.18f,.25f,.17f,.36f);
                draw(x,.13f,4.4f,.24f,.20f,.32f,.65f,.44f,.20f);
                draw(x,2.12f,4.4f,.19f,.09f,.25f,.72f,.53f,.25f);
            }
            draw(0,2.48f,4.4f,2.88f,.73f,.14f,.58f,.40f,.19f);
            display.drawSign(presentation,vp);
        }
        drawCharacters(vp,true);
        glUseProgram(program); glUniform1i(thirdCharacterLoc, 0);
        presentation.draw(vp,extraPlatformsVisible);
        bloom.finish(bloomEnabled);
        // Capture the final composited scene, before any screen-space UI.
        if(display.capture){
            display.capture=false;
            const std::string path=GalleryCapture::save(width,height);
            display.notice=path.empty()?"Screenshot failed - see console":"PNG saved in screenshots folder";
            display.noticeUntil=now+3.f;
            std::cout<<(path.empty()?"Screenshot failed":("Screenshot saved: "+path))<<"\n";
        }
        if(!display.showPanel||selectedExhibit!=0||presentation.helpVisible)
            presentation.drawInfo(selectedExhibit,extraPlatformsVisible,width,height);
        display.drawUI(presentation,lightingControls,sundial,selectedExhibit,shadow.active(),bloomEnabled,atmosphereEnabled,width,height,now);
        glfwSwapBuffers(w); glfwPollEvents();
    }
    reflection.release();
    display.release();
    presentation.release();
    shadow.release();
    samThruster.release();
    bloom.release();
    for (auto& p : fifthParts) {
        if (p.texture) glDeleteTextures(1, &p.texture);
        if (p.vbo) glDeleteBuffers(1, &p.vbo);
        if (p.vao) glDeleteVertexArrays(1, &p.vao);
    }
    for (auto& p : fourthParts) {
        if (p.texture) glDeleteTextures(1, &p.texture);
        if (p.vbo) glDeleteBuffers(1, &p.vbo);
        if (p.vao) glDeleteVertexArrays(1, &p.vao);
    }
    releaseGalleryOctagons();
    releaseWorldStar();
    for (auto& p : thirdParts) {
        if (p.texture) glDeleteTextures(1, &p.texture);
        if (p.vbo) glDeleteBuffers(1, &p.vbo);
        if (p.vao) glDeleteVertexArrays(1, &p.vao);
    }
    for (auto& p : secondParts) {
        if (p.texture)glDeleteTextures(1, &p.texture);
        if (p.vbo)glDeleteBuffers(1, &p.vbo);
        if (p.vao)glDeleteVertexArrays(1, &p.vao);
    }
    for (auto& p : parts) {
        if (p.texture)glDeleteTextures(1, &p.texture);
        if (p.vbo)glDeleteBuffers(1, &p.vbo);
        if (p.vao)glDeleteVertexArrays(1, &p.vao);
    }
    glDeleteBuffers(1, &vbo); glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);
    glfwDestroyWindow(w); glfwTerminate(); CoUninitialize();
    return 0;
}
