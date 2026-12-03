#pragma once
// V9.7: fixed chest X fire; fitted, tapered kicking-foot flame tongues.
// M toggles fire; F6 cycles Orange / Blue / Green. No position editing or cfg.
// Mesh-local fitting follows the actual posed OBJ; all FX share the Sam transform.
struct GallerySamThruster {
    GLuint program=0, vao=0, vbo=0;
    GLuint emberProgram=0, emberVAO=0, emberVBO=0;
    GLsizei vertexCount=0, emberCount=0;
    bool enabled=true;
    bool keyPrev[2]={};
    int colorMode=0; // 0 orange, 1 blue, 2 green
    float intensity=1.0f, centerZ=0.0f, warpScale=0.02f, height=1.0f;
    Vec3 chestCenter={0,0,0}, footCenter={0,0,0};
    Vec3 lo={}, hi={};
    struct Tri { Vec3 a,b,c; };
    struct Sample { Vec3 p; float w; };
    struct Emitter { Vec3 at, dir; float length, radius, seed; };
    std::vector<Tri> triangles;
    std::vector<Sample> samples;
    float lowerY=0, upperY=1;
    static float clampf(float x,float a,float b){return (std::max)(a,(std::min)(b,x));}
    static float quantile(std::vector<std::pair<float,float>> v,float q,float fallback){
        if(v.empty())return fallback;
        std::sort(v.begin(),v.end(),[](const std::pair<float,float>& a,const std::pair<float,float>& b){return a.first<b.first;});
        float sum=0;for(const auto& p:v)sum+=p.second;
        float a=0;for(const auto& p:v){a+=p.second;if(a>=sum*q)return p.first;}return v.back().first;
    }
    static Vec3 transformPoint(const Mat4& m,Vec3 p){
        return {m.m[0]*p.x+m.m[4]*p.y+m.m[8]*p.z+m.m[12],m.m[1]*p.x+m.m[5]*p.y+m.m[9]*p.z+m.m[13],m.m[2]*p.x+m.m[6]*p.y+m.m[10]*p.z+m.m[14]};
    }
    // Intersect a ray parallel to local Z with the actual mesh triangles.
    bool surface(float x,float y,float side,float& z) const {
        bool found=false;float best=-1e30f;
        for(const auto& t:triangles){
            float ax=t.b.x-t.a.x,ay=t.b.y-t.a.y,bx=t.c.x-t.a.x,by=t.c.y-t.a.y;
            float d=ax*by-ay*bx;if(std::fabs(d)<height*height*1e-10f)continue;
            float px=x-t.a.x,py=y-t.a.y;
            float u=(px*by-py*bx)/d,v=(ax*py-ay*px)/d;
            if(u<-.0001f||v<-.0001f||u+v>1.0001f)continue;
            float hit=t.a.z+u*(t.b.z-t.a.z)+v*(t.c.z-t.a.z);
            if(side*hit>best){best=side*hit;z=hit;found=true;}
        }return found;
    }
    Vec3 bandCenter(float y,float halfWidth,Vec3 fallback) const {
        std::vector<std::pair<float,float>> xs,zs;
        for(const auto& s:samples)if(std::fabs(s.p.y-y)<=halfWidth){xs.push_back({s.p.x,s.w});zs.push_back({s.p.z,s.w});}
        return {quantile(xs,.5f,fallback.x),y,quantile(zs,.5f,fallback.z)};
    }
    const char* colorName() const {
        return colorMode==1 ? "Blue" : (colorMode==2 ? "Green" : "Orange");
    }
    void rebuild(){
        if(triangles.empty())return;
        const float h=height,side=1.0f; // Keep the confirmed V9.5 initial chest side.
        const float sx=(std::max)(hi.x-lo.x,0.001f),sz=(std::max)(hi.z-lo.z,0.001f);
        Vec3 fallback={(lo.x+hi.x)*.5f,lowerY+.70f*h,centerZ};
        Vec3 c=bandCenter(fallback.y,.065f*h,fallback);
        float z=c.z+side*sz*.18f;
        surface(c.x,c.y,side,z);
        c.z=z+side*.014f*h;
        chestCenter=c;
        // Four swept flames form an X on the actual front surface, with a hot centre.
        // The local front-facing rays prevent the old free-floating centre plume.
        std::vector<float> mesh,sparks;
        auto emit=[&](Vec3 p,float t,float across,float layer,float seed){mesh.insert(mesh.end(),{p.x,p.y,p.z,t,across,layer,seed});};
        auto spark=[&](Vec3 p,Vec3 flight,int count,float salt){
            for(int i=0;i<count;++i){float seed=std::fmod(float(i+1)*.61803399f+salt,1.0f);sparks.insert(sparks.end(),{p.x,p.y,p.z,flight.x,flight.y,flight.z,float(i)/count,seed});}
        };
        for(int arm=0;arm<4;++arm){
            const float dx=(arm%2?1.0f:-1.0f),dy=(arm<2?1.0f:-1.0f);
            const float reachX=(std::min)(sx*.25f,h*.18f),reachY=h*(arm<2?.155f:.135f);
            Vec3 end=add(c,{dx*reachX,dy*reachY,side*h*.075f});
            for(int layer=0;layer<2;++layer){
                auto p=[&](float t,float a){
                    float width=h*(layer==0?.038f:.018f)*(1.0f-.72f*t);
                    float x=c.x+dx*reachX*t-dy*width*a;
                    float y=c.y+dy*reachY*t+dx*width*a;
                    float depth=c.z-side*.014f*h;
                    // follow the actual armour; lift away at the end like a flame tongue.
                    surface(x,y,side,depth);
                    float lift=h*(.014f+.038f*t*t+(layer==1?.004f:0));
                    return Vec3{x,y,depth+side*lift};
                };
                for(int j=0;j<18;++j){float a=float(j)/18,b=float(j+1)/18;float seed=.13f+arm*.19f;
                    emit(p(a,-1),a,-1,float(layer),seed);emit(p(b,-1),b,-1,float(layer),seed);emit(p(b,1),b,1,float(layer),seed);
                    emit(p(a,-1),a,-1,float(layer),seed);emit(p(b,1),b,1,float(layer),seed);emit(p(a,1),a,1,float(layer),seed);
                }
                end=p(.95f,0);
            }
            spark(end,{dx*h*.13f,dy*h*.08f,side*h*.12f},20,.17f*arm);
        }
        // Locate the extended foot and lower shin from actual mesh area, not
        // two symmetric points beneath the model. Area weighting suppresses thin ribbons.
        Vec3 ankle=bandCenter(lowerY+.075f*h,.060f*h,{fallback.x,lowerY+.075f*h,centerZ});
        Vec3 shin=bandCenter(lowerY+.235f*h,.065f*h,add(ankle,{0,h*.16f,0}));
        if(dot(sub(shin,ankle),sub(shin,ankle))<h*h*.008f)shin=add(ankle,{0,h*.16f,0});
        Vec3 axis=norm(sub(shin,ankle));
        footCenter=ankle;
        Vec3 right=norm(cross(axis,{0,0,1}));if(dot(right,right)<.01f)right=norm(cross(axis,{1,0,0}));
        Vec3 other=norm(cross(axis,right));
        // V9.7: keep the approved anchor, but fit an angular boot silhouette.
        // A short irregular flame cloak replaces the long concentric helix.
        constexpr float tau=6.28318530718f;
        struct SectionSample {float along,radial,angle,weight;};
        std::vector<SectionSample> local;
        std::vector<std::pair<float,float>> distances,axial;
        for(const auto& s:samples){
            Vec3 d=sub(s.p,ankle);float along=dot(d,axis);
            if(along<-.32f*h||along>.28f*h)continue;
            float u=dot(d,right),v=dot(d,other),r=std::sqrt(u*u+v*v);
            if(r>.21f*h)continue;
            local.push_back({along,r,std::atan2(v,u),s.w});
            distances.push_back({r,s.w});axial.push_back({along,s.w});
        }
        const float baseRadius=clampf(quantile(distances,.83f,h*.065f),.035f*h,.145f*h);
        // The ankle-to-shin axis is positive toward the knee. Keep the toe end
        // only slightly beyond the actual boot, not a long projecting cylinder.
        const float toe=clampf(quantile(axial,.012f,-.13f*h)-.038f*h,-.30f*h,-.13f*h);
        const float upper=.225f*h;
        constexpr int sections=25,sectors=32;
        float profile[sections][sectors]={};
        for(int i=0;i<sections;++i){
            float t=float(i)/(sections-1),at=upper+(toe-upper)*t;
            std::vector<std::pair<float,float>> ring;
            for(const auto& v:local)if(std::fabs(v.along-at)<.036f*h)ring.push_back({v.radial,v.weight});
            float fallbackR=quantile(ring,.86f,baseRadius);
            for(int k=0;k<sectors;++k){
                float angle=tau*k/sectors;
                std::vector<std::pair<float,float>> nearby;
                for(const auto& v:local){
                    if(std::fabs(v.along-at)>.040f*h)continue;
                    float da=std::fabs(std::remainder(v.angle-angle,tau));
                    if(da<.52f)nearby.push_back({v.radial,v.weight*(1.0f-.75f*da/.52f)});
                }
                float r=quantile(nearby,.94f,fallbackR);
                // Angular fit avoids the bulky circular shell of V9.6.
                profile[i][k]=clampf(r,.023f*h,.18f*h);
            }
        }
        auto fit=[&](float t,float angle){
            float fi=clampf(t,0,1)*(sections-1);int i=(std::min)(sections-2,int(fi));float a=fi-i;
            float f=std::fmod(angle,tau);if(f<0)f+=tau;f*=sectors/tau;
            int k=int(f)%sectors,k2=(k+1)%sectors;float b=f-std::floor(f);
            float r0=profile[i][k]*(1-b)+profile[i][k2]*b;
            float r1=profile[i+1][k]*(1-b)+profile[i+1][k2]*b;
            return r0*(1-a)+r1*a;
        };
        auto radialAt=[&](float a){return add(mul(right,std::cos(a)),mul(other,std::sin(a)));};
        auto rand01=[](float x){float f=std::sin(x*127.1f+13.7f)*43758.5453f;return f-std::floor(f);};
        // Independent tapered flames, distributed around the entire boot.
        // Every tongue has a different length, angular drift and tip lift.
        // Roots near the toe trail back toward the shin, as in a flying kick.
        for(int k=0;k<30;++k){
            float seed=rand01(float(k)+.23f),s2=rand01(float(k)+7.13f),s3=rand01(float(k)+21.8f);
            int band=k/10;
            float start=band==0?(.89f+.09f*seed):(band==1?(.57f+.22f*seed):(.32f+.23f*seed));
            float extent=(band==0?.38f:(band==1?.29f:.24f))+.20f*s2;
            float finish=(std::max)(.015f,start-extent);
            float phase=tau*float(k%10)/10.0f+band*.41f+(s3-.5f)*.38f;
            float curl=(s2-.5f)*1.28f;
            for(int layer=0;layer<2;++layer){
                auto p=[&](float t,float a){
                    float axialT=start+(finish-start)*t;
                    float w=(layer==0?.39f:.19f)*(.70f+.40f*std::sin(t*3.14159265f))*(1.0f-.94f*t);
                    float angle=phase+curl*t+.18f*std::sin(t*5.0f+seed*tau)*t+a*w;
                    float lift=h*((layer==0?.016f:.007f)+(.012f+.039f*s3)*std::pow(t,1.6f));
                    float r=fit(axialT,angle)+lift;
                    float along=upper+(toe-upper)*axialT;
                    // Slightly lift the taper away from the armour at the tip.
                    return add(add(ankle,mul(axis,along)),mul(radialAt(angle),r));
                };
                for(int j=0;j<18;++j){float a=float(j)/18,b=float(j+1)/18,fxLayer=float(layer+2);
                    emit(p(a,-1),a,-1,fxLayer,seed);emit(p(b,-1),b,-1,fxLayer,seed);emit(p(b,1),b,1,fxLayer,seed);
                    emit(p(a,-1),a,-1,fxLayer,seed);emit(p(b,1),b,1,fxLayer,seed);emit(p(a,1),a,1,fxLayer,seed);
                }
                if(layer==0&&k%3==0)spark(p(.72f,0),add(mul(axis,.11f*h),mul(radialAt(phase),.065f*h)),7,seed);
            }
        }
        // Short curled petals cover the sole and toe tip. Unlike a ring or
        // cylinder, the ends converge irregularly over the boot's end face.
        for(int k=0;k<12;++k){
            float phase=tau*k/12.0f,seed=rand01(k+39.0f);
            auto p=[&](float t,float a){
                float angle=phase+.34f*t+a*.33f*(1-.80f*t);
                float r=(fit(.91f,angle)+.013f*h)*(1.0f-.82f*t);
                float along=upper+(toe-upper)*(.91f+.10f*t)-h*.016f*seed*std::sin(t*3.14159265f);
                return add(add(ankle,mul(axis,along)),mul(radialAt(angle),r));
            };
            for(int j=0;j<12;++j){float a=float(j)/12,b=float(j+1)/12;
                emit(p(a,-1),a,-1,2.0f,seed);emit(p(b,-1),b,-1,2.0f,seed);emit(p(b,1),b,1,2.0f,seed);
                emit(p(a,-1),a,-1,2.0f,seed);emit(p(b,1),b,1,2.0f,seed);emit(p(a,1),a,1,2.0f,seed);
            }
        }
        vertexCount=static_cast<GLsizei>(mesh.size()/7);
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,mesh.size()*sizeof(float),mesh.data(),GL_STATIC_DRAW);
        emberCount=static_cast<GLsizei>(sparks.size()/8);
        glBindVertexArray(emberVAO);glBindBuffer(GL_ARRAY_BUFFER,emberVBO);
        glBufferData(GL_ARRAY_BUFFER,sparks.size()*sizeof(float),sparks.data(),GL_STATIC_DRAW);
        glBindVertexArray(0);glBindBuffer(GL_ARRAY_BUFFER,0);
        std::cout<<"Sam fire fit: "<<"+Z"<<" chest="<<chestCenter.x<<","<<chestCenter.y<<","<<chestCenter.z<<" foot="<<footCenter.x<<","<<footCenter.y<<","<<footCenter.z<<"\n";
    }
    void init(const Vec3& low,const Vec3& high,const std::vector<MaterialPart>& parts){
        lo=low;hi=high;centerZ=(low.z+high.z)*.5f;
        std::vector<std::pair<float,float>> ys;
        for(const auto& part:parts)for(size_t i=0;i+2<part.vertices.size();i+=3){
            const auto& a=part.vertices[i];const auto& b=part.vertices[i+1];const auto& c=part.vertices[i+2];
            Tri t={{a.x,a.y,a.z},{b.x,b.y,b.z},{c.x,c.y,c.z}};
            Vec3 n=cross(sub(t.b,t.a),sub(t.c,t.a));float area=std::sqrt(dot(n,n));if(!(area>0))continue;
            triangles.push_back(t);
            Vec3 p=mul(add(add(t.a,t.b),t.c),1.0f/3.0f);samples.push_back({p,area});ys.push_back({p.y,area});
        }
        lowerY=quantile(ys,.015f,low.y);upperY=quantile(ys,.99f,high.y);
        height=(std::max)(upperY-lowerY,.001f);warpScale=height*.016f;
        glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,7*sizeof(float),nullptr);glEnableVertexAttribArray(0);
        glVertexAttribPointer(1,4,GL_FLOAT,GL_FALSE,7*sizeof(float),(void*)(3*sizeof(float)));glEnableVertexAttribArray(1);
        glGenVertexArrays(1,&emberVAO);glGenBuffers(1,&emberVBO);glBindVertexArray(emberVAO);glBindBuffer(GL_ARRAY_BUFFER,emberVBO);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),nullptr);glEnableVertexAttribArray(0);
        glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float)));glEnableVertexAttribArray(1);
        glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float)));glEnableVertexAttribArray(2);
        glBindVertexArray(0);
        rebuild();
        const char* flameVS=R"GLSL(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec4 aData; // progress, across, layer, seed
uniform mat4 uMVP;
uniform float uTime;
uniform float uWarp;
uniform float uCenterZ;
uniform float uFlip;
out vec4 vData;
void main() {
    vData=aData;
    float t=aData.x;
    float phase=10.0*uTime + 23.0*t + aData.w*18.0;
    vec3 p=aPos;
    // Higher turbulent motion toward the flame tip, stable at the nozzle.
    float warp = aData.z>=2.0 ? uWarp*.65 : uWarp;
    p.x += warp*t*t*(sin(phase)+0.45*sin(phase*1.83))*0.65;
    p.y += warp*t*t*0.65*cos(phase*0.83);
    p.z = uCenterZ+(p.z-uCenterZ)*uFlip;
    gl_Position=uMVP*vec4(p,1.0);
}
)GLSL";
        const char* flameFS=R"GLSL(
#version 330 core
in vec4 vData;
out vec4 FragColor;
uniform float uTime;
uniform float uIntensity;
uniform int uColorMode;
void main() {
    float t=clamp(vData.x,0.0,1.0);
    float side=abs(vData.y);
    float layer=vData.z;
    float noise=0.11*sin(37.0*t-uTime*12.0+vData.w*18.0)
               +0.09*sin(61.0*t+uTime*7.7+vData.w*34.0);
    float edge=1.0-smoothstep(0.58,1.10,side+noise*t);
    float tip=1.0-smoothstep(0.70,1.0,t);
    float root=0.55+0.45*smoothstep(0.0,0.10,t);
    float wave=0.80+0.20*sin(uTime*14.0+23.0*t+vData.w*9.0);
    float core=exp(-side*side*8.0)*pow((1.0-t),1.3);
    // Preserve the V9.5 orange palette and add blue/green HDR alternatives.
    vec3 hot,mid,ember;
    if(uColorMode==1){
        hot=vec3(2.1,4.5,8.2);mid=vec3(.12,.95,3.5);ember=vec3(.025,.18,1.25);
    }else if(uColorMode==2){
        hot=vec3(2.4,7.3,2.25);mid=vec3(.22,3.1,.48);ember=vec3(.025,1.05,.10);
    }else{
        hot=vec3(7.2,3.8,.65);mid=vec3(3.1,.70,.035);ember=vec3(1.2,.17,.008);
    }
    bool foot=layer>=2.0;
    vec3 base=mix(mid,ember,smoothstep(.37,.95,t));
    float shell;
    if(foot){
        // Broken, flickering flame edges; narrow hot centres and soft red/blue/
        // green outer tongues. Avoid the continuous luminous tube of V9.6.
        float sgn=vData.y;
        float meander=.20*sin(19.0*t-uTime*8.5+vData.w*31.0)
                     +.13*sin(41.0*t+uTime*11.2+vData.w*57.0);
        float d=abs(sgn+meander*(.35+.65*t));
        float ragged=.10*sin(53.0*t-uTime*13.0+vData.w*19.0);
        edge=1.0-smoothstep(.28,.93,d+ragged);
        tip=1.0-smoothstep(.53,1.0,t);
        root=.50+.50*smoothstep(0.0,.14,t);
        float bootCore=exp(-d*d*13.0)*pow(1.0-t,.75);
        base=mix(mid,ember,smoothstep(.22,.98,t));
        base=mix(base,hot,bootCore*(layer>2.5?.85:.32));
        wave=.64+.36*sin(uTime*11.0+17.0*t+vData.w*42.0);
        shell=layer>2.5?.25:.13;
    }else{
        base=mix(base,hot,core*(layer>.5?.90:.33));
        shell=layer>.5?.48:.23;
    }
    float energy=edge*tip*root*wave*shell*uIntensity;
    FragColor=vec4(base*energy,1.0);
}
)GLSL";
        const char* sparkVS=R"GLSL(
#version 330 core
layout(location=0) in vec3 aStart;
layout(location=1) in vec3 aFlight;
layout(location=2) in vec2 aPhase;
uniform mat4 uMVP;
uniform float uTime;
uniform float uCenterZ;
uniform float uFlip;
uniform float uWarp;
out float vLife;
out float vSeed;
void main() {
    float t=fract(uTime*(0.48+0.42*aPhase.y)+aPhase.x);
    vec3 p=aStart + aFlight*t;
    p.x += (sin(9.0*aPhase.y+uTime*4.0)+cos(t*15.0+aPhase.y*21.0))*uWarp*t*3.0;
    p.y += sin(t*11.0+aPhase.y*17.0)*uWarp*t;
    p.z=uCenterZ+(p.z-uCenterZ)*uFlip;
    gl_Position=uMVP*vec4(p,1.0);
    gl_PointSize=clamp((13.0-5.0*t)/(max(gl_Position.w,0.3)),1.5,10.0);
    vLife=1.0-t;
    vSeed=aPhase.y;
}
)GLSL";
        const char* sparkFS=R"GLSL(
#version 330 core
in float vLife;
in float vSeed;
out vec4 FragColor;
uniform float uIntensity;
uniform int uColorMode;
void main() {
    vec2 q=gl_PointCoord*2.0-1.0;
    float r=dot(q,q);
    if(r>1.0)discard;
    float glow=(1.0-smoothstep(0.08,1.0,r))*vLife*vLife;
    vec3 c1,c2;
    if(uColorMode==1){c1=vec3(.08,.42,2.7);c2=vec3(1.1,3.0,6.2);}
    else if(uColorMode==2){c1=vec3(.07,1.0,.14);c2=vec3(1.5,5.0,1.2);}
    else{c1=vec3(2.7,.36,.025);c2=vec3(5.2,2.5,.38);}
    vec3 colour=mix(c1,c2,vSeed);
    FragColor=vec4(colour*glow*0.22*uIntensity,1.0);
}
)GLSL";
        auto link=[&](const char* vertex,const char* fragment)->GLuint {
            GLuint vert=shader(GL_VERTEX_SHADER,vertex), frag=shader(GL_FRAGMENT_SHADER,fragment);
            GLuint result=glCreateProgram();
            glAttachShader(result,vert); glAttachShader(result,frag);
            glLinkProgram(result);
            GLint linked=GL_FALSE; glGetProgramiv(result,GL_LINK_STATUS,&linked);
            if(linked!=GL_TRUE){
                char log[1024]={}; glGetProgramInfoLog(result,1024,nullptr,log);
                std::cerr << "Sam V9.7 fire shader link error: " << log << "\n";
                glDeleteProgram(result); result=0;
            }
            glDeleteShader(vert); glDeleteShader(frag);
            return result;
        };
        program=link(flameVS,flameFS);
        emberProgram=link(sparkVS,sparkFS);
    }

    void handleKeys(GLFWwindow* w) {
        const int keys[]={GLFW_KEY_M,GLFW_KEY_F6};
        for(int i=0;i<2;++i){
            const bool down=glfwGetKey(w,keys[i])==GLFW_PRESS;
            if(down&&!keyPrev[i]){
                if(i==0)enabled=!enabled;
                else {colorMode=(colorMode+1)%3;std::cout<<"Sam fire color: "<<colorName()<<"\n";}
            }
            keyPrev[i]=down;
        }
    }
    void setArmorLighting(GLuint p,const Mat4& m,float time) const {
        bool active=enabled&&program&&vertexCount>0;
        glUniform1i(glGetUniformLocation(p,"uSamFire"),active?1:0);
        if(!active)return;
        Vec3 c=transformPoint(m,chestCenter),f=transformPoint(m,footCenter);
        glUniform3f(glGetUniformLocation(p,"uSamChestLight"),c.x,c.y,c.z);
        glUniform3f(glGetUniformLocation(p,"uSamFootLight"),f.x,f.y,f.z);
        float size=height*std::sqrt(m.m[0]*m.m[0]+m.m[1]*m.m[1]+m.m[2]*m.m[2]);
        glUniform1f(glGetUniformLocation(p,"uSamFireRadius"),(std::max)(size,.01f));
        glUniform1f(glGetUniformLocation(p,"uSamFireTime"),time);
        Vec3 tint=colorMode==1?Vec3{.13f,.56f,1.25f}:(colorMode==2?Vec3{.16f,1.18f,.32f}:Vec3{1.25f,.43f,.055f});
        glUniform3f(glGetUniformLocation(p,"uSamFireTint"),tint.x,tint.y,tint.z);
    }
    void render(Mat4 vp,Mat4 samModel,float time) const {
        if(!enabled || !program || !vao || vertexCount==0)return;
        GLint priorProgram=0,priorVAO=0;
        GLint srcRGB=GL_SRC_ALPHA,dstRGB=GL_ONE_MINUS_SRC_ALPHA;
        GLint srcA=GL_SRC_ALPHA,dstA=GL_ONE_MINUS_SRC_ALPHA;
        GLboolean depthMask=GL_TRUE;
        GLboolean wasBlend=glIsEnabled(GL_BLEND);
        GLboolean wasPointSize=glIsEnabled(GL_PROGRAM_POINT_SIZE);
        glGetIntegerv(GL_CURRENT_PROGRAM,&priorProgram);
        glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&priorVAO);
        glGetIntegerv(GL_BLEND_SRC_RGB,&srcRGB);
        glGetIntegerv(GL_BLEND_DST_RGB,&dstRGB);
        glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcA);
        glGetIntegerv(GL_BLEND_DST_ALPHA,&dstA);
        glGetBooleanv(GL_DEPTH_WRITEMASK,&depthMask);
        glEnable(GL_BLEND);
        // Premultiplied HDR energy: luminous highlights without opaque rectangles.
        glBlendFunc(GL_ONE,GL_ONE);
        glDepthMask(GL_FALSE);
        Mat4 mvp=multiply(vp,samModel);
        const float side=1.0f; // geometry already fitted to selected surface; do not mirror again
        glUseProgram(program);
        glUniformMatrix4fv(glGetUniformLocation(program,"uMVP"),1,GL_FALSE,mvp.m);
        glUniform1f(glGetUniformLocation(program,"uTime"),time);
        glUniform1f(glGetUniformLocation(program,"uIntensity"),intensity);
            glUniform1i(glGetUniformLocation(program,"uColorMode"),colorMode);
        glUniform1f(glGetUniformLocation(program,"uWarp"),warpScale);
        glUniform1f(glGetUniformLocation(program,"uCenterZ"),centerZ);
        glUniform1f(glGetUniformLocation(program,"uFlip"),side);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES,0,vertexCount);
        if(emberProgram && emberVAO && emberCount) {
            glEnable(GL_PROGRAM_POINT_SIZE);
            glUseProgram(emberProgram);
            glUniformMatrix4fv(glGetUniformLocation(emberProgram,"uMVP"),1,GL_FALSE,mvp.m);
            glUniform1f(glGetUniformLocation(emberProgram,"uTime"),time);
            glUniform1f(glGetUniformLocation(emberProgram,"uIntensity"),intensity);
            glUniform1i(glGetUniformLocation(emberProgram,"uColorMode"),colorMode);
            glUniform1f(glGetUniformLocation(emberProgram,"uWarp"),warpScale);
            glUniform1f(glGetUniformLocation(emberProgram,"uCenterZ"),centerZ);
            glUniform1f(glGetUniformLocation(emberProgram,"uFlip"),side);
            glBindVertexArray(emberVAO);
            glDrawArrays(GL_POINTS,0,emberCount);
        }
        glBindVertexArray(static_cast<GLuint>(priorVAO));
        glUseProgram(static_cast<GLuint>(priorProgram));
        glBlendFuncSeparate(srcRGB,dstRGB,srcA,dstA);
        glDepthMask(depthMask);
        if(!wasPointSize)glDisable(GL_PROGRAM_POINT_SIZE);
        if(!wasBlend)glDisable(GL_BLEND);
    }
    void release() {
        if(vbo)glDeleteBuffers(1,&vbo);
        if(vao)glDeleteVertexArrays(1,&vao);
        if(emberVBO)glDeleteBuffers(1,&emberVBO);
        if(emberVAO)glDeleteVertexArrays(1,&emberVAO);
        if(program)glDeleteProgram(program);
        if(emberProgram)glDeleteProgram(emberProgram);
        program=vao=vbo=emberProgram=emberVAO=emberVBO=0;
    }
};
