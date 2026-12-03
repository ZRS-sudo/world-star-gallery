#pragma once
// V5: real octagonal display bases. Header depends on OpenGL and Mat4 helpers from main.cpp.
// Base mesh is a unit octagonal prism spanning y=-0.5 to 0.5.
static bool extraPlatformsVisible=true;
struct GalleryPlatformSpot { float x,z; };
static const GalleryPlatformSpot kExhibitSpots[4]={
    {-3.12f,-2.0f},{3.12f,-2.0f},{-3.12f,2.15f},{3.12f,2.15f}
};
struct OctagonMesh { GLuint vao=0,vbo=0; GLsizei count=0; };
static OctagonMesh galleryOctagon;

static void initGalleryOctagons(){
    std::vector<float> a;
    const float pi=3.14159265358979323846f;
    auto push=[&](float x,float y,float z){a.push_back(x);a.push_back(y);a.push_back(z);};
    auto tri=[&](float ax,float ay,float az,float bx,float by,float bz,float cx,float cy,float cz){
        push(ax,ay,az);push(bx,by,bz);push(cx,cy,cz);
    };
    for(int i=0;i<8;i++){
        const float a0=2*pi*(i+0.5f)/8, a1=2*pi*(i+1.5f)/8;
        const float x0=.5f*std::cos(a0),z0=.5f*std::sin(a0);
        const float x1=.5f*std::cos(a1),z1=.5f*std::sin(a1);
        tri(0,.5f,0,x0,.5f,z0,x1,.5f,z1); // top cap
        tri(0,-.5f,0,x1,-.5f,z1,x0,-.5f,z0); // bottom
        tri(x0,-.5f,z0,x1,-.5f,z1,x1,.5f,z1);
        tri(x0,-.5f,z0,x1,.5f,z1,x0,.5f,z0);
    }
    galleryOctagon.count=(GLsizei)(a.size()/3);
    glGenVertexArrays(1,&galleryOctagon.vao);glGenBuffers(1,&galleryOctagon.vbo);
    glBindVertexArray(galleryOctagon.vao);glBindBuffer(GL_ARRAY_BUFFER,galleryOctagon.vbo);
    glBufferData(GL_ARRAY_BUFFER,a.size()*sizeof(float),a.data(),GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,3*sizeof(float),nullptr);
    glEnableVertexAttribArray(0);
}
static void releaseGalleryOctagons(){
    if(galleryOctagon.vbo)glDeleteBuffers(1,&galleryOctagon.vbo);
    if(galleryOctagon.vao)glDeleteVertexArrays(1,&galleryOctagon.vao);
}
// All uniforms and draw state handled here; no extra libraries required.
template<class CubeDraw>
static void drawGalleryExhibitPlatforms(Mat4 vp,GLint mvpLoc,GLint modelLoc,GLint colorLoc,
    GLint texturedLoc,GLint roomLoc,GLint normalLoc,GLuint cubeVao,CubeDraw&& cubeDraw){
    const float identity3[9]={1,0,0,0,1,0,0,0,1};
    glUniform1i(roomLoc,1);glUniform1i(texturedLoc,0);
    glUniformMatrix3fv(normalLoc,1,GL_FALSE,identity3);
    auto oct=[&](float x,float y,float z,float width,float height,float r,float g,float b){
        Mat4 m=model(x,y,z,width,height,width);
        Mat4 mvp=multiply(vp,m);
        glUniformMatrix4fv(mvpLoc,1,GL_FALSE,mvp.m);
        glUniformMatrix4fv(modelLoc,1,GL_FALSE,m.m);
        glUniform3f(colorLoc,r,g,b);
        glBindVertexArray(galleryOctagon.vao);
        glDrawArrays(GL_TRIANGLES,0,galleryOctagon.count);
    };
    for(int i=0;i<4;i++){
        const float x=kExhibitSpots[i].x,z=kExhibitSpots[i].z;
        // 3 octagonal layers, all below y=0.32. Light-coloured narrow band looks luminous.
        oct(x,.095f,z,1.40f,.19f,.073f,.047f,.14f);
        oct(x,.198f,z,1.36f,.025f,.93f,.62f,.22f);
        oct(x,.245f,z,1.27f,.072f,.27f,.15f,.41f);
        oct(x,.290f,z,1.17f,.021f,.60f,.37f,.82f);
        // Gold-framed front identification plaque; no misleading text label.
        glBindVertexArray(cubeVao);
        cubeDraw(x,.265f,z+.67f,.56f,.115f,.065f,.74f,.48f,.19f);
        cubeDraw(x,.267f,z+.705f,.47f,.078f,.008f,.16f,.10f,.26f);
        // Miniature floor lights along the left and right perimeter of each exhibit.
        cubeDraw(x-.83f,.028f,z,.032f,.043f,1.07f,.44f,.19f,.67f);
        cubeDraw(x+.83f,.028f,z,.032f,.043f,1.07f,.44f,.19f,.67f);
    }
    glBindVertexArray(cubeVao);
}
