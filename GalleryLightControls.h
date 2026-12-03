#pragma once
// Per-exhibit exposure and contrast, separate projected-shadow opacity.
// No file I/O, no new dependencies; all adjustments are runtime-only.
struct GalleryLightControls {
    float exposure[5]={1,1,1,1,1};
    float contrast[5]={1,1,1,1,1};
    float shadowStrength=1.0f;
    bool rim=true, reflection=true;
    bool previous[9]={};
    void keys(GLFWwindow* w,int selected){
        const int keys[]={GLFW_KEY_UP,GLFW_KEY_DOWN,GLFW_KEY_PAGE_UP,GLFW_KEY_PAGE_DOWN,
                          GLFW_KEY_RIGHT,GLFW_KEY_LEFT,GLFW_KEY_HOME,GLFW_KEY_F3,GLFW_KEY_F4};
        for(int k=0;k<9;++k){
            bool down=glfwGetKey(w,keys[k])==GLFW_PRESS;
            if(down&&!previous[k]){
                const int start=selected>=1&&selected<=5?selected-1:0;
                const int end=selected>=1&&selected<=5?selected:5;
                for(int i=start;i<end;++i){
                    if(k<=1) exposure[i]=std::clamp(exposure[i]+(k==0?.10f:-.10f),.4f,2.0f);
                    if(k==2||k==3) contrast[i]=std::clamp(contrast[i]+(k==2?.10f:-.10f),.5f,1.8f);
                    if(k==6) exposure[i]=contrast[i]=1.f;
                }
                if(k==4||k==5) shadowStrength=std::clamp(shadowStrength+(k==4?.10f:-.10f),0.f,1.4f);
                if(k==6)shadowStrength=1.f;
                if(k==7)rim=!rim;
                if(k==8)reflection=!reflection;
                std::cout<<"Lighting: "<<status(selected)<<" | Rim "<<(rim?"ON":"OFF")<<" | Mirror "<<(reflection?"ON":"OFF")<<"\n";
            }
            previous[k]=down;
        }
    }
    static std::string percent(float x){return std::to_string(int(x*100.f+.5f))+"%";}
    std::string status(int selected)const{
        auto value=[&](const float* a){
            if(selected>=1&&selected<=5)return percent(a[selected-1]);
            for(int i=1;i<5;++i)if(std::abs(a[i]-a[0])>.001f)return std::string("Mixed");
            return percent(a[0]);
        };
        return (selected>=1&&selected<=5?"#"+std::to_string(selected):std::string("All"))+
            " Light "+value(exposure)+" Contrast "+value(contrast)+" Shadow "+percent(shadowStrength);
    }
    void bindGlobal(GLuint p)const{
        glUniform1i(glGetUniformLocation(p,"uRimEnabled"),rim?1:0);
        glUniform1f(glGetUniformLocation(p,"uCastShadowStrength"),shadowStrength);
    }
    void bindCharacter(GLuint p,int i)const{
        glUniform1f(glGetUniformLocation(p,"uCharacterExposure"),exposure[i]);
        glUniform1f(glGetUniformLocation(p,"uCharacterContrast"),contrast[i]);
        glUniform1i(glGetUniformLocation(p,"uCharacterIndex"),i);
    }
};
