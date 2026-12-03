#pragma once
// World Star OBJ renderer. Stage material colors emulate missing Blender textures.
// Requires Vec3, Vertex, Index, parseIndex(), idx(), and Mat4/model/multiply in main.cpp.
struct StageMaterial { float r,g,b,alpha; StageMaterial(float R=.25f,float G=.16f,float B=.38f,float A=1.f):r(R),g(G),b(B),alpha(A){} };
struct StagePart { std::string name; bool roof=false; int effect=0; std::vector<Vertex> vertices; GLuint vao=0,vbo=0,texture=0; StageMaterial mat; };
static std::vector<StagePart> stageParts;
static bool stageVisible=true;
static bool roofVisible=true; // T: overhead screen/platform/lighting rig

static StageMaterial stageFallback(const std::string& name) {
    if(name=="M_LED_Curtain")return StageMaterial(.018f,.010f,.043f,1.f);
    if(name=="M_LED_Screen")return StageMaterial(.35f,.20f,.43f,1.f);
    if(name=="M_Gold_Emissive")return StageMaterial(1.f,.69f,.22f,1.f);
    if(name=="M_Gold_Glow")return StageMaterial(.98f,.62f,.27f,1.f);
    if(name=="M_Gold_Stage")return StageMaterial(.62f,.44f,.18f,1.f);
    if(name=="M_Ground_Moon")return StageMaterial(.42f,.37f,.41f,1.f);
    if(name=="M_Lamp_Lens")return StageMaterial(1.f,.93f,.63f,1.f);
    if(name=="M_Floor_Light_Strips" || name=="M_Column_Light_Strips" || name=="M_Light_Strips")return StageMaterial(.75f,.38f,.90f,1.f);
    if(name=="M_Platform_Glass")return StageMaterial(.32f,.18f,.45f,.44f);
    if(name=="M_Column_Glass")return StageMaterial(.32f,.24f,.48f,.75f);
    if(name=="M_Rig_Metal" || name=="M_Screen_Frame")return StageMaterial(.050f,.035f,.075f,1.f);
    if(name=="M_Stage_Fog")return StageMaterial(.15f,.10f,.23f,.0f);
    if(name=="M_Stage_Ground_Glass")return StageMaterial(.11f,.07f,.19f,1.f);
    if(name=="M_Stage_Stone")return StageMaterial(.23f,.19f,.27f,1.f);
    if(name=="M_Walkway")return StageMaterial(.21f,.16f,.29f,1.f);
    if(name=="lizi")return StageMaterial(.69f,.41f,.90f,1.f);
    return StageMaterial(.36f,.28f,.45f,1.f);
}
static bool loadWorldStar(const std::string& folder) {
    std::ifstream file(folder+"world_star_stage.obj");
    if(!file){std::cerr<<"World Star OBJ not found: "<<folder<<"world_star_stage.obj\n";return false;}
    std::vector<Vec3> xyz,normals;
    std::vector<float> uv;
    std::map<std::string,size_t> materialIndex;
    std::string line,current="default",currentObject="";
    bool roofObject=false;
    auto getPart=[&]() -> StagePart& {
        const std::string groupKey=current+"#"+currentObject;
        auto it=materialIndex.find(groupKey);
        if(it!=materialIndex.end())return stageParts[it->second];
        size_t i=stageParts.size();materialIndex[groupKey]=i;
        stageParts.emplace_back();stageParts.back().name=current;stageParts.back().roof=roofObject;
        stageParts.back().mat=stageFallback(current);
        stageParts.back().effect=(currentObject=="LED_Curtain" && current=="M_LED_Curtain") ? 1 :
                                 (currentObject=="Screen_Platform" && current=="M_Platform_Glass") ? 2 :
                                 (current=="M_Ground_Moon" || current=="M_Stage_Stone" ||
                                  current=="M_Walkway" || current=="M_Stage_Ground_Glass") ? 3 : 0;
        return stageParts.back();
    };
    while(std::getline(file,line)){
        if(line.compare(0,2,"v ")==0){std::istringstream ss(line.substr(2));Vec3 p{};ss>>p.x>>p.y>>p.z;xyz.push_back(p);}
        else if(line.compare(0,3,"vt ")==0){std::istringstream ss(line.substr(3));float a=0,b=0;ss>>a>>b;uv.push_back(a);uv.push_back(b);}
        else if(line.compare(0,3,"vn ")==0){std::istringstream ss(line.substr(3));Vec3 n{};ss>>n.x>>n.y>>n.z;normals.push_back(n);}
        else if(line.compare(0,2,"o ")==0){
            currentObject=strip(line.substr(2));
            roofObject=(currentObject=="Screen_Platform" || currentObject=="Screen_Rig" ||
                        currentObject=="Rig_Light_Rows" || currentObject=="LED_Screen_Cube");
        }
        else if(line.compare(0,7,"usemtl ")==0)current=strip(line.substr(7));
        else if(line.compare(0,2,"f ")==0){
            std::istringstream ss(line.substr(2));std::string word;std::vector<Index> f;
            while(ss>>word)f.push_back(parseIndex(word));
            auto& part=getPart();
            for(size_t k=1;k+1<f.size();k++){
                Index tri[3]={f[0],f[k],f[k+1]};
                for(auto a:tri){
                    Vertex vertex{};int n=idx(a.v,(int)xyz.size());
                    if(n<0||n>=(int)xyz.size())continue;
                    auto p=xyz[n];vertex.x=p.x;vertex.y=p.y;vertex.z=p.z;
                    n=idx(a.t,(int)uv.size()/2);if(n>=0 && n<(int)uv.size()/2){vertex.u=uv[2*n];vertex.v=1.f-uv[2*n+1];}
                    n=idx(a.n,(int)normals.size());if(n>=0&&n<(int)normals.size()){
                        vertex.nx=normals[n].x;vertex.ny=normals[n].y;vertex.nz=normals[n].z;
                    }
                    part.vertices.push_back(vertex);
                }
            }
        }
    }
    // OpenGL texture upload uses the already initialized WIC loadPNG() in main.cpp.
    const std::map<std::string,std::string> materialTextures={
      {"M_LED_Screen","world_star_tex/led_screen_content.png"},
      {"M_Gold_Stage","world_star_tex/crepe_satin_Diffuse_1k.png"},
      {"M_Ground_Moon","world_star_tex/moon_diffuse.png"},
      {"M_Stage_Stone","world_star_tex/stone_diffuse.png"},
      {"M_Walkway","world_star_tex/stone_diffuse.png"}
    };
    std::map<std::string,GLuint> textureCache;
    for(auto& p:stageParts){
        auto tx=materialTextures.find(p.name);
        if(tx!=materialTextures.end()){
            const std::string path=folder+tx->second;
            auto cached=textureCache.find(path);
            if(cached==textureCache.end()){
                GLuint id=loadPNG(path);
                textureCache[path]=id;
                p.texture=id;
            }else p.texture=cached->second;
        }
    }
    for(auto& p:stageParts){
        if(p.vertices.empty())continue;
        glGenVertexArrays(1,&p.vao);glGenBuffers(1,&p.vbo);
        glBindVertexArray(p.vao);glBindBuffer(GL_ARRAY_BUFFER,p.vbo);
        glBufferData(GL_ARRAY_BUFFER,p.vertices.size()*sizeof(Vertex),p.vertices.data(),GL_STATIC_DRAW);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)0);glEnableVertexAttribArray(0);
        glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(3*sizeof(float)));glEnableVertexAttribArray(1);
        glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(5*sizeof(float)));glEnableVertexAttribArray(2);
    }
    std::cout<<"World Star loaded: "<<xyz.size()<<" vertices, "<<stageParts.size()<<" material groups.\n";
    return !stageParts.empty();
}
static void drawWorldStar(Mat4 vp,GLint mvpLoc,GLint modelLoc,GLint colorLoc,
                          GLint texturedLoc,GLint roomLoc,GLint normalLoc,GLint stageEffectLoc){
    const float identity3[9]={1,0,0,0,1,0,0,0,1};
    // OBJ Blender -Z forward/Y up. Original geometry spans about +/-70 in X/Z.
    Mat4 m=model(0.f,0.f,0.f,.10f,.10f,.10f);
    Mat4 mvp=multiply(vp,m);
    glUniformMatrix4fv(mvpLoc,1,GL_FALSE,mvp.m);
    glUniformMatrix4fv(modelLoc,1,GL_FALSE,m.m);
    glUniformMatrix3fv(normalLoc,1,GL_FALSE,identity3);
    glUniform1i(roomLoc,1);glUniform1i(texturedLoc,0);
    // Opaque objects first, alpha/glass surfaces after. Disable culling to preserve thin decorations.
    for(int pass=0;pass<2;pass++)for(const auto& p:stageParts){
        if(!p.vao || p.mat.alpha<.05f || (p.roof && !roofVisible))continue;
        bool translucent=p.mat.alpha<.99f;
        if((pass==0 && translucent)||(pass==1 && !translucent))continue;
        glUniform3f(colorLoc,p.mat.r,p.mat.g,p.mat.b);
        glUniform1i(stageEffectLoc,p.effect);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D,p.texture);
        glUniform1i(texturedLoc,p.texture ? 1 : 0);
        glBindVertexArray(p.vao);
        glDrawArrays(GL_TRIANGLES,0,(GLsizei)p.vertices.size());
    }
    glUniform1i(texturedLoc,0);
    glUniform1i(stageEffectLoc,0);
}
static void releaseWorldStar(){
    std::vector<GLuint> destroyed;
    for(auto& p:stageParts){
        if(p.vbo)glDeleteBuffers(1,&p.vbo);
        if(p.vao)glDeleteVertexArrays(1,&p.vao);
        if(p.texture && std::find(destroyed.begin(),destroyed.end(),p.texture)==destroyed.end()){
            destroyed.push_back(p.texture); glDeleteTextures(1,&p.texture);
        }
    }
    stageParts.clear();
}
