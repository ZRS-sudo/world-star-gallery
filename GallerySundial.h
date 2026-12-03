#pragma once
// All directions point from the scene towards the light. Same direction is
// used in the lighting shader and in the orthographic shadow camera.
struct GallerySundial {
    bool enabled=false, automatic=false;
    bool prevMode=false,prevAuto=false,prevReset=false;
    float azimuth=30.f,elevation=28.f;
    static constexpr float rad=3.14159265358979323846f/180.f;
    Vec3 direction() const {
        float a=azimuth*rad,e=elevation*rad;
        return norm({std::cos(e)*std::cos(a),std::sin(e),std::cos(e)*std::sin(a)});
    }
    Vec3 color() const {
        float t=std::clamp((elevation-15.f)/65.f,0.f,1.f);
        return {1.f,.70f+.28f*t,.43f+.49f*t};
    }
    void update(GLFWwindow* w,float dt){
        bool mode=glfwGetKey(w,GLFW_KEY_F5)==GLFW_PRESS;
        bool run=glfwGetKey(w,GLFW_KEY_Y)==GLFW_PRESS;
        bool reset=glfwGetKey(w,GLFW_KEY_END)==GLFW_PRESS;
        if(mode&&!prevMode)enabled=!enabled;
        if(enabled&&run&&!prevAuto)automatic=!automatic;
        if(enabled&&reset&&!prevReset){azimuth=30.f;elevation=28.f;automatic=false;}
        prevMode=mode;prevAuto=run;prevReset=reset;
        if(!enabled)return;
        dt=std::clamp(dt,0.f,.05f);
        float h=float(glfwGetKey(w,GLFW_KEY_8)==GLFW_PRESS)-float(glfwGetKey(w,GLFW_KEY_7)==GLFW_PRESS);
        float v=float(glfwGetKey(w,GLFW_KEY_9)==GLFW_PRESS)-float(glfwGetKey(w,GLFW_KEY_6)==GLFW_PRESS);
        if(h!=0.f||v!=0.f)automatic=false;
        azimuth=std::fmod(azimuth+(h*60.f+(automatic?12.f:0.f))*dt+360.f,360.f);
        elevation=std::clamp(elevation+v*40.f*dt,15.f,80.f);
    }
    void bind(GLuint p) const {
        Vec3 d=direction(),c=color();
        glUniform1i(glGetUniformLocation(p,"uSundial"),enabled?1:0);
        glUniform3f(glGetUniformLocation(p,"uSunDirection"),d.x,d.y,d.z);
        glUniform3f(glGetUniformLocation(p,"uSunColor"),c.x,c.y,c.z);
    }
    std::string status() const {
        if(!enabled)return "F5 Sun OFF";
        return "F5 Sun "+std::to_string(int(azimuth))+"deg / "+std::to_string(int(elevation))+"deg | Y Auto "+(automatic?"ON":"OFF");
    }
};
