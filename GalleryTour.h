#pragma once
// V8 exhibit navigation. Depends on Vec3, camera globals, kExhibitSpots and GLFW.
// Keys: 1 = central Remielle exhibit; 2..5 = reserved side platforms; 0 = overview.
static int selectedExhibit = 0;
static bool galleryTourPrev[6] = { false, false, false, false, false, false };

static void galleryTourLookAt(Vec3 eye, Vec3 target) {
    cameraPos = eye;
    Vec3 dir = norm(sub(target, eye));
    yaw = std::atan2(dir.z, dir.x) * 180.0f / 3.14159265358979323846f;
    pitch = std::atan2(dir.y, std::sqrt(dir.x * dir.x + dir.z * dir.z))
          * 180.0f / 3.14159265358979323846f;
    firstMouse = true;
    flyMode = true;
    overheadView = false;
}
static void galleryTourFocus(int number) {
    selectedExhibit = number;
    if (number == 0) {
        galleryTourLookAt({0.0f, 6.4f, 4.1f}, {0.0f, 0.0f, 0.0f});
    } else if (number == 1) {
        // Frame the central character rather than the whole roof.
        galleryTourLookAt({0.0f, 1.43f, 2.25f}, {0.0f, 0.86f, 0.0f});
    } else {
        const auto& exhibit = kExhibitSpots[number - 2];
        // Both cameras view the models from the public-facing side of the exhibition.
        // Small horizontal offset makes clothing and silhouette easier to read.
        const float sideways = (number == 2) ? -0.20f : 0.20f;
        if (number == 5) {
            // Fifth exhibit: Doro, keep octagonal platform and the model in view.
            galleryTourLookAt({exhibit.x + 0.20f, 1.12f, exhibit.z + 1.55f},
                              {exhibit.x, 0.77f, exhibit.z});
        } else if (number == 4) {
            // Fourth exhibit, elevated medium close-up to frame Sam and platform.
            galleryTourLookAt({exhibit.x - 0.35f, 1.40f, exhibit.z + 2.00f},
                              {exhibit.x, 0.83f, exhibit.z});
        } else if (number == 3) {
            // V8.8: close three-quarter hero framing based on the user's screenshot.
            // Keep the existing Wandi yaw, static pose, platform height and all textures.
            // Stand closer to Wandi so the face, raised knee and flowing cape remain readable.
            galleryTourLookAt({exhibit.x + 0.62f, 1.21f, exhibit.z + 1.47f},
                              {exhibit.x, 0.88f, exhibit.z});
        } else {
            galleryTourLookAt({exhibit.x + sideways, 1.36f, exhibit.z + 2.15f},
                              {exhibit.x, 0.81f, exhibit.z});
        }
    }
}
static void galleryTourKeys(GLFWwindow* window) {
    const int keys[] = { GLFW_KEY_0, GLFW_KEY_1, GLFW_KEY_2,
                         GLFW_KEY_3, GLFW_KEY_4, GLFW_KEY_5 };
    for (int i = 0; i < 6; ++i) {
        const bool down = glfwGetKey(window, keys[i]) == GLFW_PRESS;
        if (down && !galleryTourPrev[i]) galleryTourFocus(i);
        galleryTourPrev[i] = down;
    }
}

// V8.6: Each side exhibit has its own rotation (degrees around world Y).
// J / K adjust the focused character by 15 degrees; U restores the V8.6 default.
static float exhibitYawDeg[4] = { 180.0f, -55.0f, 0.0f, 0.0f };
static const float exhibitDefaultYawDeg[4] = { 180.0f, -55.0f, 0.0f, 0.0f };
static bool exhibitRotatePrev[3] = { false, false, false };
static void galleryCharacterRotationKeys(GLFWwindow* window) {
    // S.A.M is locked; track key edges even while it is selected.
    const bool adjustable=selectedExhibit>=2 && selectedExhibit<=5 && selectedExhibit!=4;
    const int keys[3] = { GLFW_KEY_J, GLFW_KEY_K, GLFW_KEY_U };
    for (int i = 0; i < 3; ++i) {
        const bool down = glfwGetKey(window, keys[i]) == GLFW_PRESS;
        if (adjustable && down && !exhibitRotatePrev[i]) {
            float& angle = exhibitYawDeg[selectedExhibit - 2];
            if (i == 0) angle -= 15.0f;
            if (i == 1) angle += 15.0f;
            if (i == 2) angle = exhibitDefaultYawDeg[selectedExhibit - 2];
            if (angle > 180.0f) angle -= 360.0f;
            if (angle < -180.0f) angle += 360.0f;
        }
        exhibitRotatePrev[i] = down;
    }
}
// Wandi's baked pose has an elevated foot. Give the model a small individual
// height adjustment, without altering other exhibits or the original OBJ.
// Real stand top is near y=0.3005. Default 0.235 lowers it by 7 cm in scene units.
static float wandiPlatformTopY = 0.235f;
static bool wandiHeightPrev[2] = {false, false};
static void galleryWandiHeightKeys(GLFWwindow* window) {
    const int keys[2] = {GLFW_KEY_COMMA, GLFW_KEY_PERIOD};
    for (int i = 0; i < 2; ++i) {
        bool down = glfwGetKey(window, keys[i]) == GLFW_PRESS;
        if (selectedExhibit == 3 && down && !wandiHeightPrev[i]) {
            wandiPlatformTopY += (i == 0) ? -0.015f : 0.015f;
            wandiPlatformTopY = (std::max)(0.10f, (std::min)(0.37f, wandiPlatformTopY));
        }
        wandiHeightPrev[i] = down;
    }
}

static const char* galleryTourLabel() {
    switch (selectedExhibit) {
    case 1: return "1: Remielle Dan";
    case 2: return "2: Endministrator";
    case 3: return "3: Mydei";
    case 4: return "4: S.A.M";
    case 5: return "5: Doro";
    default: return "0: Overview / free roam";
    }
}

// Guided presentation: use the existing tested exhibit cameras. A slow push-in
// at each stop avoids travelling through the roof or other exhibits.
struct GalleryAutoTour {
    bool active=false, previous=false;
    int stop=1;
    float start=0.f, savedYaw=0.f,savedPitch=0.f;
    Vec3 eye{},direction{};
    void focus(int n,float now){
        stop=n;start=now;galleryTourFocus(n);eye=cameraPos;direction=front();
        savedYaw=yaw;savedPitch=pitch;
    }
    void update(GLFWwindow* w,float now,bool& info,bool help,bool sideVisible,const bool loaded[5]){
        const bool down=glfwGetKey(w,GLFW_KEY_F11)==GLFW_PRESS;
        const bool pressed=down&&!previous;previous=down;
        const int manualKeys[]={GLFW_KEY_0,GLFW_KEY_1,GLFW_KEY_2,GLFW_KEY_3,GLFW_KEY_4,GLFW_KEY_5,
            GLFW_KEY_W,GLFW_KEY_A,GLFW_KEY_S,GLFW_KEY_D,GLFW_KEY_SPACE,GLFW_KEY_LEFT_CONTROL,GLFW_KEY_RIGHT_CONTROL,
            GLFW_KEY_R,GLFW_KEY_V,GLFW_KEY_C,GLFW_KEY_F};
        bool manual=false;
        for(int k:manualKeys)if(glfwGetKey(w,k)==GLFW_PRESS)manual=true;
        auto available=[&](int n){return loaded[n-1]&&(n==1||sideVisible);};
        auto next=[&](int n){for(int i=1;i<=5;++i){int k=(n+i-1)%5+1;if(available(k))return k;}return 0;};
        if(pressed){
            if(active){active=false;return;}
            int first=next(0);if(first==0||help||manual)return;
            active=true;info=true;focus(first,now);
        }else if(active&&(manual||help||std::abs(yaw-savedYaw)>.35f||std::abs(pitch-savedPitch)>.35f)){
            active=false;return;
        }
        if(!active)return;
        if(!available(stop)||now-start>=10.f){
            int n=next(stop);if(n==0){active=false;return;}focus(n,now);
        }
        float t=(std::max)(0.f,(std::min)(1.f,(now-start)/10.f));
        float ease=t*t*(3.f-2.f*t);
        cameraPos=add(eye,mul(direction,.12f*ease));
    }
};
