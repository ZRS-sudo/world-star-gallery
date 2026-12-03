#pragma once
#include <cmath>

// Four procedural 3D sculptures assembled from box primitives.
// Uses the already active gallery shader and draw(x,y,z,sx,sy,sz,r,g,b) callback.
// Each sculpture has its own plinth, title stripe and distinctive silhouette.
template<typename Draw>
void drawGalleryExhibits(Draw draw, float timeSeconds) {
    // Architectural trim and rear-wall feature panels.
    draw(0.0f, 3.72f, -5.83f, 11.5f, 0.075f, 0.13f, 0.19f, 0.22f, 0.34f);
    draw(0.0f, 0.23f, -5.83f, 11.5f, 0.06f, 0.13f, 0.26f, 0.29f, 0.40f);
    for (float x : {-5.75f, 5.75f}) {
        draw(x, 1.9f, -5.74f, 0.10f, 3.50f, 0.18f, 0.26f, 0.30f, 0.43f);
    }
    // Display boards: geometric accents, not texture-based text.
    for (float x : {-3.8f, 3.8f}) {
        draw(x, 2.55f, -5.78f, 2.8f, 0.85f, 0.09f, 0.23f, 0.26f, 0.39f);
        draw(x, 2.89f, -5.72f, 2.35f, 0.035f, 0.02f, 0.79f, 0.70f, 0.84f);
    }
    const float pos[4][2] = {
        {-3.90f, -3.65f}, {3.90f, -3.65f},
        {-3.90f, 1.10f}, {3.90f, 1.10f}
    };
    for (int i = 0; i < 4; ++i) {
        const float x = pos[i][0], z = pos[i][1];
        draw(x, 0.15f, z, 1.70f, 0.30f, 1.65f, 0.16f, 0.19f, 0.29f);
        draw(x, 0.33f, z, 1.45f, 0.07f, 1.40f, 0.57f, 0.63f, 0.77f);
        draw(x, 0.39f, z + 0.60f, 1.15f, 0.022f, 0.04f, 0.88f, 0.74f, 0.83f);
    }
    // Exhibit 2: CRYSTAL — stacked tapered faceted silhouette with floating crown.
    {
        float x = pos[0][0], z = pos[0][1];
        draw(x, 0.82f, z, 0.70f, 0.90f, 0.70f, 0.42f, 0.64f, 0.83f);
        draw(x, 1.42f, z, 0.46f, 0.55f, 0.46f, 0.68f, 0.78f, 0.94f);
        draw(x, 1.90f, z, 0.23f, 0.38f, 0.23f, 0.85f, 0.83f, 0.98f);
        draw(x, 2.25f + 0.05f * std::sin(timeSeconds), z, 0.37f, 0.11f, 0.37f, 0.95f, 0.73f, 0.83f);
    }
    // Exhibit 3: ARCH — two pillars with bridges and a hanging geometric pendant.
    {
        float x = pos[1][0], z = pos[1][1];
        for(float ox : {-0.47f, 0.47f}) {
            draw(x + ox, 1.10f, z, 0.23f, 1.50f, 0.25f, 0.53f, 0.62f, 0.84f);
            draw(x + ox, 1.93f, z, 0.38f, 0.13f, 0.40f, 0.87f, 0.78f, 0.89f);
        }
        draw(x, 2.13f, z, 1.40f, 0.25f, 0.36f, 0.75f, 0.66f, 0.87f);
        draw(x, 1.66f, z, 0.18f, 0.54f, 0.18f, 0.95f, 0.82f, 0.76f);
    }
    // Exhibit 4: TWIN SPIRES — offset columns with metallic top plates.
    {
        float x = pos[2][0], z = pos[2][1];
        draw(x - 0.34f, 1.03f, z + 0.18f, 0.43f, 1.35f, 0.43f, 0.64f, 0.74f, 0.87f);
        draw(x + 0.33f, 1.24f, z - 0.18f, 0.38f, 1.75f, 0.38f, 0.77f, 0.67f, 0.85f);
        draw(x - 0.34f, 1.77f, z + 0.18f, 0.56f, 0.13f, 0.56f, 0.93f, 0.79f, 0.86f);
        draw(x + 0.33f, 2.18f, z - 0.18f, 0.49f, 0.15f, 0.49f, 0.85f, 0.83f, 0.97f);
    }
    // Exhibit 5: CELESTIAL CROSS — radial cube-arm abstract sculpture.
    {
        float x = pos[3][0], z = pos[3][1];
        draw(x, 1.26f, z, 0.33f, 1.30f, 0.34f, 0.89f, 0.73f, 0.80f);
        draw(x, 1.58f, z, 1.26f, 0.27f, 0.28f, 0.63f, 0.76f, 0.91f);
        draw(x, 1.58f, z, 0.27f, 0.27f, 1.13f, 0.78f, 0.79f, 0.96f);
        draw(x, 2.12f, z, 0.47f, 0.18f, 0.47f, 0.97f, 0.86f, 0.79f);
    }
}
