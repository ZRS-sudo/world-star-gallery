#pragma once
// Half-resolution planar reflection for the original floor at y=0.0021.
// Character geometry only; transparent empty pixels preserve the original floor.
struct GalleryReflection {
    GLuint fbo=0,color=0,depth=0;
    int width=0,height=0;
    bool valid=false;
    static constexpr float planeY=.0021f;
    void release(){
        if(fbo)glDeleteFramebuffers(1,&fbo);
        if(color)glDeleteTextures(1,&color);
        if(depth)glDeleteRenderbuffers(1,&depth);
        fbo=color=depth=0; width=height=0;valid=false;
    }
    bool resize(int w,int h){
        const int rw=(std::max)(1,w/2),rh=(std::max)(1,h/2);
        if(width==rw&&height==rh)return valid;
        release();width=rw;height=rh;
        glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,0);
        glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glGenTextures(1,&color);glBindTexture(GL_TEXTURE_2D,color);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,width,height,0,GL_RGBA,GL_FLOAT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color,0);
        glGenRenderbuffers(1,&depth);glBindRenderbuffer(GL_RENDERBUFFER,depth);
        glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,width,height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);glReadBuffer(GL_COLOR_ATTACHMENT0);
        valid=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        glBindRenderbuffer(GL_RENDERBUFFER,0);glBindTexture(GL_TEXTURE_2D,0);
        glBindFramebuffer(GL_FRAMEBUFFER,0);glActiveTexture(GL_TEXTURE0);
        if(!valid)std::cerr<<"Floor reflection unavailable; continuing without it.\n";
        return valid;
    }
    bool begin(int w,int h){
        if(!resize(w,h))return false;
        glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,0);glActiveTexture(GL_TEXTURE0);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);glViewport(0,0,width,height);
        glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);
        glFrontFace(GL_CW); // reversed winding in the reflected view
        glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        return true;
    }
    void end(){
        glFrontFace(GL_CCW);glBindFramebuffer(GL_FRAMEBUFFER,0);
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    }
    Mat4 reflectedVP(const Mat4& vp)const{return multiply(vp,model(0,2*planeY,0,1,-1,1));}
    void bind(GLuint p,bool active,int w,int h)const{
        glUniform1i(glGetUniformLocation(p,"uReflectionEnabled"),active&&valid?1:0);
        glUniform1i(glGetUniformLocation(p,"uReflectionMap"),4);
        glUniform2f(glGetUniformLocation(p,"uReflectionViewport"),float(w),float(h));
        glUniform1f(glGetUniformLocation(p,"uReflectionPlane"),planeY);
        glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,active&&valid?color:0);glActiveTexture(GL_TEXTURE0);
    }
};
