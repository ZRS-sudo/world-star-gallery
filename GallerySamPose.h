#pragma once
// Locked final S.A.M exhibit transform (V9.1 approved default).
static constexpr float samPitchDegrees=-30.0f;
static constexpr float samRollDegrees=0.0f;
static constexpr float samScaleFactor=1.30f;
static constexpr float samYawDegrees=0.0f;
static Mat4 gallerySamThreeAxisModel(const Vec3& minP, const Vec3& maxP,
                                    float positionX, float positionZ, float finalScale,
                                    float yawDegrees, float pitchDegrees, float rollDegrees,
                                    float platformTopY, float outNormal[9]) {
    constexpr float rad = 3.14159265358979323846f / 180.0f;
    const float cy = std::cos(yawDegrees * rad), sy = std::sin(yawDegrees * rad);
    const float cx = std::cos(pitchDegrees * rad), sx = std::sin(pitchDegrees * rad);
    const float cz = std::cos(rollDegrees * rad), sz = std::sin(rollDegrees * rad);
    // Rotations in world axes, ordered Y (turn), X (pitch), Z (roll).
    Mat4 yawM = {}; yawM.m[0]=cy; yawM.m[2]=-sy; yawM.m[5]=1.0f;
    yawM.m[8]=sy; yawM.m[10]=cy; yawM.m[15]=1.0f;
    Mat4 pitchM = {}; pitchM.m[0]=1.0f; pitchM.m[5]=cx; pitchM.m[6]=sx;
    pitchM.m[9]=-sx; pitchM.m[10]=cx; pitchM.m[15]=1.0f;
    Mat4 rollM = {}; rollM.m[0]=cz; rollM.m[1]=sz; rollM.m[4]=-sz;
    rollM.m[5]=cz; rollM.m[10]=1.0f; rollM.m[15]=1.0f;
    Mat4 rotate = multiply(multiply(yawM, pitchM), rollM);
    for (int c=0; c<3; ++c) for (int r=0; r<3; ++r)
        outNormal[c*3+r] = rotate.m[c*4+r];
    const float centerX = (minP.x + maxP.x)*0.5f;
    const float centerY = (minP.y + maxP.y)*0.5f;
    const float centerZ = (minP.z + maxP.z)*0.5f;
    // Pivot at the geometric centre: even a full 360-degree pitch stays in place.
    // For steep pitches, the character can intentionally pass through the platform.
    const float targetY = platformTopY + finalScale*(maxP.y-minP.y)*0.5f;
    Mat4 result = rotate;
    for (int c=0; c<3; ++c) for (int r=0; r<3; ++r)
        result.m[c*4+r] *= finalScale;
    result.m[12] = positionX - finalScale*(rotate.m[0]*centerX + rotate.m[4]*centerY + rotate.m[8]*centerZ);
    result.m[13] = targetY - finalScale*(rotate.m[1]*centerX + rotate.m[5]*centerY + rotate.m[9]*centerZ);
    result.m[14] = positionZ - finalScale*(rotate.m[2]*centerX + rotate.m[6]*centerY + rotate.m[10]*centerZ);
    result.m[15] = 1.0f;
    return result;
}
