#pragma once
#include "GalleryDisplayFont.h"
// CPU raster UI; uses the existing presentation shader/quad, no extra asset files.
namespace GalleryDisplayArt {
struct RGB{unsigned char r,g,b;};
constexpr RGB bg{23,19,34},card{37,30,50},gold{231,190,113},white{242,234,249},muted{175,163,195},purple{167,126,223},green{124,221,179},track{66,54,83};
struct Canvas{
    int w,h;std::vector<unsigned char> pixels;
    Canvas(int W,int H):w(W),h(H),pixels(size_t(W)*H*3){rect(0,0,w,h,bg);}
    void pixel(int x,int y,RGB c,unsigned char a=255){if(x<0||x>=w||y<0||y>=h)return;size_t i=(size_t(y)*w+x)*3;pixels[i]=(pixels[i]*(255-a)+c.r*a)/255;pixels[i+1]=(pixels[i+1]*(255-a)+c.g*a)/255;pixels[i+2]=(pixels[i+2]*(255-a)+c.b*a)/255;}
    void rect(int x,int y,int W,int H,RGB c){for(int j=(std::max)(0,y);j<(std::min)(h,y+H);++j)for(int i=(std::max)(0,x);i<(std::min)(w,x+W);++i)pixel(i,j,c);}
    void text(int x,int y,const std::string& s,RGB c=white,int scale=1){for(unsigned char ch:s){if(ch>=32&&ch<=126){const auto& g=galleryGlyphs[ch-32];for(int j=0;j<24;++j)for(int i=0;i<12;++i)if(g[j*12+i])for(int dy=0;dy<scale;++dy)for(int dx=0;dx<scale;++dx)pixel(x+i*scale+dx,y+j*scale+dy,c,g[j*12+i]);}x+=12*scale;}}
    void centered(int y,const std::string& s,RGB c=white,int scale=1){text((w-int(s.size())*12*scale)/2,y,s,c,scale);}
};
inline Canvas entrance(){Canvas c(768,192);c.rect(0,0,768,192,gold);c.rect(4,4,760,184,bg);c.rect(14,14,740,164,card);c.centered(30,"WORLD STAR GALLERY",gold,2);c.centered(102,"FIVE WORLDS  /  ONE EXHIBITION",white);c.centered(137,"INTERACTIVE 3D GALLERY",muted);return c;}
inline Canvas panel(const GalleryLightControls& light,const GallerySundial& sun,int selected,bool shadows,bool bloom,bool atmosphere){
    Canvas c(528,624);c.rect(0,0,528,5,gold);c.text(22,18,"LIGHT STUDIO",gold,2);c.text(22,72,"TAB: Close     0-5: Select exhibit",muted);
    const char* names[]={"ALL EXHIBITS","Remielle Dan","Endministrator","Mydei","S.A.M","Doro"};int ix=selected>=1&&selected<=5?selected-1:0;
    c.rect(18,110,492,54,card);c.text(32,126,names[selected>=0&&selected<=5?selected:0],white);
    auto bar=[&](int y,const std::string& label,float v,float lo,float hi,bool mixed=false){c.text(24,y,label,white);std::string n=mixed?"Mixed":GalleryLightControls::percent(v);c.text(504-int(n.size())*12,y,n,gold);c.rect(24,y+29,480,9,track);if(!mixed)c.rect(24,y+29,int(480*std::clamp((v-lo)/(hi-lo),0.f,1.f)),9,purple);};
    auto mixed=[&](const float* values){if(selected!=0)return false;for(int i=1;i<5;++i)if(std::abs(values[i]-values[0])>.001f)return true;return false;};
    bar(180,"UP/DOWN   Exposure",light.exposure[ix],.4f,2.f,mixed(light.exposure));
    bar(239,"PGUP/PGDN Contrast",light.contrast[ix],.5f,1.8f,mixed(light.contrast));
    bar(298,"LEFT/RIGHT Shadow",light.shadowStrength,0.f,1.4f);
    c.rect(18,357,492,126,card);c.text(30,365,std::string("F5  Sundial: ")+(sun.enabled?"ON":"OFF"),sun.enabled?green:muted);
    c.text(30,395,"7/8 Azimuth     "+std::to_string(int(sun.azimuth))+" deg",white);c.text(30,422,"6/9 Elevation   "+std::to_string(int(sun.elevation))+" deg",white);
    c.text(30,449,std::string("Y Auto: ")+(sun.automatic?"ON":"OFF")+"   END: Reset",muted);
    auto status=[&](int x,int y,const char* name,bool on){c.text(x,y,std::string(name)+(on?" ON":" OFF"),on?green:muted);};
    status(24,498,"F3 Rim",light.rim);status(270,498,"F4 Mirror",light.reflection);status(24,526,"F9 Shadow",shadows);status(270,526,"P Bloom",bloom);status(24,554,"F2 Atmosphere",atmosphere);
    c.text(24,592,"HOME Reset light   X Capture PNG",gold);return c;
}
inline Canvas strip(const std::string& msg){Canvas c(768,40);c.rect(0,0,768,2,gold);c.centered(8,msg,white);return c;}
}
#ifndef GALLERY_DISPLAY_CPU_TEST
struct GalleryDisplay {
    GLuint sign=0,panelTex=0,stripTex=0;bool showPanel=false,gate=true,capture=false;bool prev[4]={};std::string lastPanel,lastStrip;float noticeUntil=0.f;std::string notice;
    static void upload(GLuint& tex,const GalleryDisplayArt::Canvas& c){
        if(!tex)glGenTextures(1,&tex);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex);
        GLint old=4;glGetIntegerv(GL_UNPACK_ALIGNMENT,&old);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,c.w,c.h,0,GL_RGB,GL_UNSIGNED_BYTE,c.pixels.data());glPixelStorei(GL_UNPACK_ALIGNMENT,old);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);glBindTexture(GL_TEXTURE_2D,0);
    }
    void init(){upload(sign,GalleryDisplayArt::entrance());}
    void keys(GLFWwindow* w,GalleryAutoTour& tour){
        const int ks[]={GLFW_KEY_TAB,GLFW_KEY_E,GLFW_KEY_O,GLFW_KEY_X};
        for(int i=0;i<4;++i){bool down=glfwGetKey(w,ks[i])==GLFW_PRESS;if(down&&!prev[i]){if(i==0)showPanel=!showPanel;if(i==1){tour.active=false;selectedExhibit=0;galleryTourLookAt({0.f,1.65f,6.70f},{0.f,1.35f,0.f});}if(i==2)gate=!gate;if(i==3)capture=true;}prev[i]=down;}
    }
    void drawSign(const GalleryPresentation& p,Mat4 vp)const{
        if(!gate||!sign||!p.program)return;glUseProgram(p.program);glBindVertexArray(p.vao);glActiveTexture(GL_TEXTURE0);glUniform1i(glGetUniformLocation(p.program,"uScreen"),0);
        p.quad(sign,multiply(vp,model(0.f,2.48f,4.471f,2.76f,.69f,1.f)));p.quad(sign,multiply(vp,model(0.f,2.48f,4.329f,-2.76f,.69f,1.f)));glBindTexture(GL_TEXTURE_2D,0);glBindVertexArray(0);
    }
    static void screen(const GalleryPresentation& p,GLuint tex,float cx,float cy,float pw,float ph,int w,int h){
        if(!p.program||!tex||w<=0||h<=0)return;GLboolean depth=glIsEnabled(GL_DEPTH_TEST),blend=glIsEnabled(GL_BLEND),cull=glIsEnabled(GL_CULL_FACE);
        glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glUseProgram(p.program);glBindVertexArray(p.vao);glActiveTexture(GL_TEXTURE0);glUniform1i(glGetUniformLocation(p.program,"uScreen"),1);
        p.quad(tex,model(2.f*cx/w-1.f,1.f-2.f*cy/h,0.f,2.f*pw/w,2.f*ph/h,1.f));glBindTexture(GL_TEXTURE_2D,0);glBindVertexArray(0);if(depth)glEnable(GL_DEPTH_TEST);if(blend)glEnable(GL_BLEND);if(cull)glEnable(GL_CULL_FACE);
    }
    void drawUI(const GalleryPresentation& p,const GalleryLightControls& l,const GallerySundial& s,int sel,bool shadows,bool bloom,bool atmosphere,int w,int h,float now){
        if(showPanel&&!p.helpVisible){std::string key=l.status(sel)+s.status()+std::to_string(int(s.azimuth))+":"+std::to_string(int(s.elevation))+std::to_string(s.automatic)+std::to_string(l.rim)+std::to_string(l.reflection)+std::to_string(shadows)+std::to_string(bloom)+std::to_string(atmosphere);if(key!=lastPanel||!panelTex){upload(panelTex,GalleryDisplayArt::panel(l,s,sel,shadows,bloom,atmosphere));lastPanel=key;}
            float pw=(std::min)(w*.38f,h*.85f*528.f/624.f),ph=pw*624.f/528.f;screen(p,panelTex,w*.018f+pw*.5f,h*.5f,pw,ph,w,h);}
        std::string msg;if(now<noticeUntil)msg=notice;else if(p.helpVisible)msg="TAB Light panel | E Entrance | O Gate | X Clean PNG";
        if(!msg.empty()){if(msg!=lastStrip||!stripTex){upload(stripTex,GalleryDisplayArt::strip(msg));lastStrip=msg;}float pw=(std::min)(w*.92f,768.f),ph=pw*40.f/768.f;screen(p,stripTex,w*.5f,h-ph*.5f-4,pw,ph,w,h);}
    }
    void release(){if(sign)glDeleteTextures(1,&sign);if(panelTex)glDeleteTextures(1,&panelTex);if(stripTex)glDeleteTextures(1,&stripTex);}
};
#endif
