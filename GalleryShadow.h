#pragma once
// Character-only directional shadow map. Gallery geometry receives shadows;
// the decorative roof is intentionally excluded from the caster pass.
struct GalleryShadow {
    GLuint fbo=0, depth=0, program=0;
    GLint mvpLoc=-1, texturedLoc=-1;
    int size=2048;
    bool valid=false, enabled=true, keyWasDown=false;
    Mat4 lightVP{};
    void init() {
        const char* vs=R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aUV;
uniform mat4 uLightMVP;
out vec2 vUV;
void main(){vUV=aUV;gl_Position=uLightMVP*vec4(aPos,1.0);}
)GLSL";
        const char* fs=R"GLSL(
#version 330 core
in vec2 vUV;
uniform sampler2D uTexture;
uniform int uTextured;
void main(){if(uTextured==1 && texture(uTexture,vUV).a<0.28) discard;}
)GLSL";
        GLuint v=shader(GL_VERTEX_SHADER,vs),f=shader(GL_FRAGMENT_SHADER,fs);
        program=glCreateProgram();glAttachShader(program,v);glAttachShader(program,f);glLinkProgram(program);
        glDeleteShader(v);glDeleteShader(f);
        GLint ok=0;glGetProgramiv(program,GL_LINK_STATUS,&ok);
        if(!ok){std::cerr<<"Gallery shadow shader link failed\n";return;}
        mvpLoc=glGetUniformLocation(program,"uLightMVP");texturedLoc=glGetUniformLocation(program,"uTextured");
        glUseProgram(program);glUniform1i(glGetUniformLocation(program,"uTexture"),0);
        glGenFramebuffers(1,&fbo);glGenTextures(1,&depth);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,depth);
        glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,size,size,0,GL_DEPTH_COMPONENT,GL_FLOAT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_BORDER);
        const float border[]={1,1,1,1};glTexParameterfv(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,border);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depth,0);
        glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);
        valid=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        glBindFramebuffer(GL_FRAMEBUFFER,0);glBindTexture(GL_TEXTURE_2D,0);
        setDirection({-.30f,1.0f,.23f},false);
        if(!valid)std::cerr<<"Gallery shadow framebuffer unavailable; shadows disabled.\n";
    }
    // Refit a directional light camera; the low sun needs a wider depth range.
    void setDirection(Vec3 towardLight,bool sundial){
        Vec3 eye=mul(norm(towardLight),sundial?14.f:9.f);
        Mat4 projection{};
        const float radius=sundial?7.5f:6.5f,nearZ=.1f,farZ=sundial?30.f:20.f;
        projection.m[0]=projection.m[5]=1.0f/radius;
        projection.m[10]=-2.0f/(farZ-nearZ);
        projection.m[14]=-(farZ+nearZ)/(farZ-nearZ);projection.m[15]=1;
        lightVP=multiply(projection,lookAt(eye,{0,0,0}));
    }
    void keys(GLFWwindow* w){bool down=glfwGetKey(w,GLFW_KEY_F9)==GLFW_PRESS;if(down&&!keyWasDown)enabled=!enabled;keyWasDown=down;}
    bool active() const{return valid&&enabled;}
    void begin(){
        glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,0);glActiveTexture(GL_TEXTURE0);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);glViewport(0,0,size,size);
        glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glClear(GL_DEPTH_BUFFER_BIT);
        glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glUseProgram(program);
    }
    void draw(const std::vector<MaterialPart>& pieces,const Mat4& m){
        Mat4 mvp=multiply(lightVP,m);glUniformMatrix4fv(mvpLoc,1,GL_FALSE,mvp.m);
        for(const auto& p:pieces){if(!p.vao)continue;glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,p.texture);glUniform1i(texturedLoc,p.texture?1:0);glBindVertexArray(p.vao);glDrawArrays(GL_TRIANGLES,0,(GLsizei)p.vertices.size());}
    }
    void end(){glBindFramebuffer(GL_FRAMEBUFFER,0);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);}
    void bind(GLuint sceneProgram){
        glUniform1i(glGetUniformLocation(sceneProgram,"uShadowEnabled"),active()?1:0);
        glUniform1i(glGetUniformLocation(sceneProgram,"uShadowMap"),3);
        glUniformMatrix4fv(glGetUniformLocation(sceneProgram,"uLightVP"),1,GL_FALSE,lightVP.m);
        glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,active()?depth:0);glActiveTexture(GL_TEXTURE0);
    }
    void release(){if(depth)glDeleteTextures(1,&depth);if(fbo)glDeleteFramebuffers(1,&fbo);if(program)glDeleteProgram(program);}
};
