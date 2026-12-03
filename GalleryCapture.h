#pragma once
#include <cstdint>
// Lossless RGB PNG: filter 0, zlib stored blocks, no third-party encoder.
namespace GalleryCapture {
using Bytes=std::vector<unsigned char>;
inline void be32(Bytes& b,uint32_t v){for(int i=3;i>=0;--i)b.push_back(static_cast<unsigned char>(v>>(8*i)));}
inline uint32_t crc(const unsigned char* p,size_t n){
    static const auto table=[](){std::array<uint32_t,256> t{};for(uint32_t i=0;i<256;++i){uint32_t c=i;for(int j=0;j<8;++j)c=(c&1)?0xedb88320u^(c>>1):c>>1;t[i]=c;}return t;}();
    uint32_t c=0xffffffffu;for(size_t i=0;i<n;++i)c=table[(c^p[i])&255]^(c>>8);return c^0xffffffffu;
}
inline void chunk(Bytes& out,const char* type,const Bytes& data){be32(out,static_cast<uint32_t>(data.size()));size_t start=out.size();out.insert(out.end(),type,type+4);out.insert(out.end(),data.begin(),data.end());be32(out,crc(out.data()+start,data.size()+4));}
inline Bytes encode(const Bytes& rgb,int w,int h){
    if(w<=0||h<=0||uint64_t(w)*h>40000000u||rgb.size()!=size_t(w)*h*3)return {};
    Bytes raw;raw.reserve((size_t(w)*3+1)*h);
    // glReadPixels starts at bottom-left; PNG starts at top-left.
    for(int y=h-1;y>=0;--y){raw.push_back(0);auto begin=rgb.begin()+size_t(y)*w*3;raw.insert(raw.end(),begin,begin+size_t(w)*3);}
    Bytes z={0x78,0x01};uint32_t a=1,b=0;
    for(size_t i=0;i<raw.size();){size_t n=(std::min)(size_t(65535),raw.size()-i);uint16_t len=static_cast<uint16_t>(n),inv=static_cast<uint16_t>(~len);z.push_back(i+n==raw.size()?1:0);z.push_back(len&255);z.push_back(len>>8);z.push_back(inv&255);z.push_back(inv>>8);z.insert(z.end(),raw.begin()+i,raw.begin()+i+n);for(size_t j=i;j<i+n;++j){a=(a+raw[j])%65521u;b=(b+a)%65521u;}i+=n;}
    be32(z,(b<<16)|a);Bytes out={137,80,78,71,13,10,26,10},ihdr;be32(ihdr,w);be32(ihdr,h);ihdr.insert(ihdr.end(),{8,2,0,0,0});chunk(out,"IHDR",ihdr);chunk(out,"IDAT",z);chunk(out,"IEND",{});return out;
}
#ifndef GALLERY_CAPTURE_CPU_TEST
inline std::string save(int w,int h){
    if(w<=0||h<=0||uint64_t(w)*h>40000000u)return {};
    Bytes rgb(size_t(w)*h*3);GLint align=4,readFbo=0,readBuf=GL_BACK,pbo=0;
    glGetIntegerv(GL_PACK_ALIGNMENT,&align);glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&readFbo);glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,0);glGetIntegerv(GL_READ_BUFFER,&readBuf);glReadBuffer(GL_BACK);glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,rgb.data());
    GLenum err=glGetError();glPixelStorei(GL_PACK_ALIGNMENT,align);glBindBuffer(GL_PIXEL_PACK_BUFFER,pbo);glReadBuffer(readBuf);glBindFramebuffer(GL_READ_FRAMEBUFFER,readFbo);
    if(err!=GL_NO_ERROR){std::cerr<<"Screenshot read error: "<<err<<"\n";return {};}
    Bytes png=encode(rgb,w,h);if(png.empty())return {};
    if(!CreateDirectoryW(L"screenshots",nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return {};
    SYSTEMTIME st{};GetLocalTime(&st);static unsigned int serial=0;
    std::ostringstream name;name<<"screenshots/WorldStar_"<<std::setfill('0')<<st.wYear<<std::setw(2)<<st.wMonth<<std::setw(2)<<st.wDay<<"_"<<std::setw(2)<<st.wHour<<std::setw(2)<<st.wMinute<<std::setw(2)<<st.wSecond<<"_"<<std::setw(3)<<st.wMilliseconds<<"_"<<++serial<<".png";
    std::ofstream file(name.str(),std::ios::binary);file.write(reinterpret_cast<const char*>(png.data()),static_cast<std::streamsize>(png.size()));file.close();return file?name.str():std::string();
}
#endif
}
