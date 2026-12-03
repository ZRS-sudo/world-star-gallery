#pragma once
// OpenGL 3.3 screen-space bloom: HDR scene -> bright-pass -> separable Gaussian blur -> tone mapping.
// Include AFTER shader() in main.cpp. No extra third-party dependencies.
struct GalleryBloom {
    GLuint sceneFBO=0, sceneColor=0, depthRBO=0, pingFBO[2]={}, pingTexture[2]={};
    GLuint quadVAO=0,quadVBO=0,extractProgram=0,blurProgram=0,compositeProgram=0;
    int width=0,height=0; bool valid=false;
    float exposure=0.76f;
    float bloomStrength=0.34f;
    static GLuint makeProgram(const char* vs,const char* fs){
        GLuint a=shader(GL_VERTEX_SHADER,vs),b=shader(GL_FRAGMENT_SHADER,fs),p=glCreateProgram();
        glAttachShader(p,a);glAttachShader(p,b);glLinkProgram(p);glDeleteShader(a);glDeleteShader(b);
        GLint ok=0;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok){char log[1024]={};glGetProgramInfoLog(p,1024,nullptr,log);std::cerr<<"Bloom shader link: "<<log<<"\n";glDeleteProgram(p);return 0;}return p;
    }
    void init(){
        const char* vs=R"(#version 330 core
layout(location=0) in vec2 aPos;out vec2 uv;
void main(){uv=aPos*.5+.5;gl_Position=vec4(aPos,0,1);})";
        const char* extract=R"(#version 330 core
in vec2 uv;out vec4 FragColor;uniform sampler2D uImage;
void main(){vec3 c=texture(uImage,uv).rgb;float brightness=dot(c,vec3(.2126,.7152,.0722));
float k=smoothstep(1.05,1.75,brightness);FragColor=vec4(c*k,1.0);})";
        const char* blur=R"(#version 330 core
in vec2 uv;out vec4 FragColor;uniform sampler2D uImage;uniform bool uHorizontal;
void main(){vec2 d=1.0/vec2(textureSize(uImage,0));vec2 o=uHorizontal?vec2(d.x,0):vec2(0,d.y);
vec3 c=texture(uImage,uv).rgb*.227027;
for(int i=1;i<5;i++){float w[4]=float[4](.1945946,.1216216,.054054,.016216);c+=texture(uImage,uv+o*float(i)).rgb*w[i-1];c+=texture(uImage,uv-o*float(i)).rgb*w[i-1];}
FragColor=vec4(c,1.0);})";
        const char* composite=R"(#version 330 core
in vec2 uv;out vec4 FragColor;uniform sampler2D uScene;uniform sampler2D uBloom;uniform bool uBloomOn;uniform float uExposure;uniform float uBloomStrength;
void main(){vec3 base=texture(uScene,uv).rgb;vec3 halo=texture(uBloom,uv).rgb;
vec3 hdr=base+(uBloomOn?halo*uBloomStrength:vec3(0));vec3 mapped=vec3(1)-exp(-hdr*uExposure);
mapped=pow(mapped,vec3(1.0/2.2));FragColor=vec4(mapped,1);})";
        extractProgram=makeProgram(vs,extract);blurProgram=makeProgram(vs,blur);compositeProgram=makeProgram(vs,composite);
        float points[]={-1,-1, 1,-1,-1,1, -1,1, 1,-1, 1,1};
        glGenVertexArrays(1,&quadVAO);glGenBuffers(1,&quadVBO);
        glBindVertexArray(quadVAO);glBindBuffer(GL_ARRAY_BUFFER,quadVBO);
        glBufferData(GL_ARRAY_BUFFER,sizeof(points),points,GL_STATIC_DRAW);
        glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,2*sizeof(float),nullptr);glEnableVertexAttribArray(0);
        valid=extractProgram && blurProgram && compositeProgram;
    }
    void resize(int w,int h){
        if(w==width && h==height)return;
        width=w;height=h;
        if(sceneColor)glDeleteTextures(1,&sceneColor);
        if(depthRBO)glDeleteRenderbuffers(1,&depthRBO);
        if(sceneFBO)glDeleteFramebuffers(1,&sceneFBO);
        glDeleteTextures(2,pingTexture);glDeleteFramebuffers(2,pingFBO);
        sceneColor=depthRBO=sceneFBO=0;pingTexture[0]=pingTexture[1]=0;pingFBO[0]=pingFBO[1]=0;
        if(w<=0||h<=0||!valid)return;
        glGenFramebuffers(1,&sceneFBO);glBindFramebuffer(GL_FRAMEBUFFER,sceneFBO);
        glGenTextures(1,&sceneColor);glBindTexture(GL_TEXTURE_2D,sceneColor);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,w,h,0,GL_RGBA,GL_FLOAT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,sceneColor,0);
        glGenRenderbuffers(1,&depthRBO);glBindRenderbuffer(GL_RENDERBUFFER,depthRBO);
        glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,w,h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,depthRBO);
        valid=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        glGenFramebuffers(2,pingFBO);glGenTextures(2,pingTexture);
        for(int i=0;i<2;i++){
            glBindFramebuffer(GL_FRAMEBUFFER,pingFBO[i]);glBindTexture(GL_TEXTURE_2D,pingTexture[i]);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,w,h,0,GL_RGBA,GL_FLOAT,nullptr);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,pingTexture[i],0);
            valid=valid&&(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
        }
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        if(!valid)std::cerr<<"Bloom FBO incomplete; disabled.\n";
    }
    void begin(int w,int h){resize(w,h);glBindFramebuffer(GL_FRAMEBUFFER,valid?sceneFBO:0);glViewport(0,0,w,h);}
    void finish(bool enabled){
        if(!valid)return;
        glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);
        glBindVertexArray(quadVAO);
        glBindFramebuffer(GL_FRAMEBUFFER,pingFBO[0]);glViewport(0,0,width,height);
        glUseProgram(extractProgram);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,sceneColor);
        glUniform1i(glGetUniformLocation(extractProgram,"uImage"),0);glDrawArrays(GL_TRIANGLES,0,6);
        bool horizontal=true;int lastIndex=0;
        glUseProgram(blurProgram);glUniform1i(glGetUniformLocation(blurProgram,"uImage"),0);
        for(int i=0;i<10;i++){
            int output=horizontal?1:0,input=1-output;
            glBindFramebuffer(GL_FRAMEBUFFER,pingFBO[output]);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,pingTexture[input]);
            glUniform1i(glGetUniformLocation(blurProgram,"uHorizontal"),horizontal?1:0);
            glDrawArrays(GL_TRIANGLES,0,6);lastIndex=output;horizontal=!horizontal;
        }
        glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,width,height);
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(compositeProgram);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,sceneColor);
        glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,pingTexture[lastIndex]);
        glUniform1i(glGetUniformLocation(compositeProgram,"uScene"),0);
        glUniform1i(glGetUniformLocation(compositeProgram,"uBloom"),1);
        glUniform1i(glGetUniformLocation(compositeProgram,"uBloomOn"),enabled?1:0);
        glUniform1f(glGetUniformLocation(compositeProgram,"uExposure"),exposure);
        glUniform1f(glGetUniformLocation(compositeProgram,"uBloomStrength"),bloomStrength);
        glDrawArrays(GL_TRIANGLES,0,6);
        glActiveTexture(GL_TEXTURE0);glEnable(GL_BLEND);glEnable(GL_DEPTH_TEST);
    }
    void release(){
        glDeleteProgram(extractProgram);glDeleteProgram(blurProgram);glDeleteProgram(compositeProgram);
        if(quadVBO)glDeleteBuffers(1,&quadVBO);if(quadVAO)glDeleteVertexArrays(1,&quadVAO);
        if(sceneColor)glDeleteTextures(1,&sceneColor);if(depthRBO)glDeleteRenderbuffers(1,&depthRBO);
        if(sceneFBO)glDeleteFramebuffers(1,&sceneFBO);
        glDeleteTextures(2,pingTexture);glDeleteFramebuffers(2,pingFBO);
    }
};
