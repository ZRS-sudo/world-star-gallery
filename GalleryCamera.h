#pragma once
// Included after Vec3, add/sub/mul/norm/cross/front, and camera globals
// are defined in main.cpp. No extra .cpp is needed.
static bool flyMode = false;
static bool previousF = false;
static bool previousR = false;
static bool previousV = false;
static bool previousC = false;
static bool overheadView = false;

void keyboard(GLFWwindow* w, float dt) {
    if (glfwGetKey(w, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(w, GLFW_TRUE);

    const bool fPressed = glfwGetKey(w, GLFW_KEY_F) == GLFW_PRESS;
    if (fPressed && !previousF) flyMode = !flyMode;
    previousF = fPressed;

    const bool rPressed = glfwGetKey(w, GLFW_KEY_R) == GLFW_PRESS;
    if (rPressed && !previousR) {
        cameraPos = { 0.0f, 1.65f, 4.8f };
        yaw = -90.0f;
        pitch = -5.0f;
        overheadView = false;
        firstMouse = true;
    }
    previousR = rPressed;

    const bool vPressed = glfwGetKey(w, GLFW_KEY_V) == GLFW_PRESS;
    if (vPressed && !previousV) {
        overheadView = !overheadView;
        if (overheadView) {
            cameraPos = { 0.0f, 7.0f, 0.7f };
            yaw = -90.0f; pitch = -83.0f;
            flyMode = true;
        } else {
            cameraPos = { 0.0f, 1.65f, 4.8f };
            yaw = -90.0f; pitch = -5.0f;
            flyMode = false;
        }
        firstMouse = true;
    }
    previousV = vPressed;

    const bool cPressed = glfwGetKey(w, GLFW_KEY_C) == GLFW_PRESS;
    if (cPressed && !previousC) {
        cameraPos = { 0.0f, 1.65f, 4.8f };
        yaw = -90.0f; pitch = -5.0f;
        overheadView = false;
        firstMouse = true;
    }
    previousC = cPressed;

    // Walk mode stays at a fixed altitude during WASD movement.
    // Fly mode allows forwards/backwards travel along camera pitch.
    Vec3 forward = front();
    if (!flyMode) {
        forward.y = 0.0f;
        forward = norm(forward);
    }
    const Vec3 right = norm(cross(front(), { 0.0f, 1.0f, 0.0f }));
    const float speed = (glfwGetKey(w, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
                         glfwGetKey(w, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS)
                        ? 8.0f : 3.0f;
    const float step = speed * dt;

    if (glfwGetKey(w, GLFW_KEY_W) == GLFW_PRESS) cameraPos = add(cameraPos, mul(forward, step));
    if (glfwGetKey(w, GLFW_KEY_S) == GLFW_PRESS) cameraPos = sub(cameraPos, mul(forward, step));
    if (glfwGetKey(w, GLFW_KEY_D) == GLFW_PRESS) cameraPos = add(cameraPos, mul(right, step));
    if (glfwGetKey(w, GLFW_KEY_A) == GLFW_PRESS) cameraPos = sub(cameraPos, mul(right, step));

    if (flyMode) {
        if (glfwGetKey(w, GLFW_KEY_SPACE) == GLFW_PRESS) cameraPos.y += step;
        if (glfwGetKey(w, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS ||
            glfwGetKey(w, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS) cameraPos.y -= step;
    }
}
