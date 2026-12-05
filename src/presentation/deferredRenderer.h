#pragma once

#include "ofMain.h"
#include "domain/scene/scene.h"
#include "domain/camera/sceneCamera.h"
#include "presentation/renderer.h"

class DeferredRenderer {
public:
    void setup();
    void draw(const Scene & scene, SceneCamera & camera, const SkyboxViewOptions & skybox,
        SkyboxCatalog & skyboxes);

private:
    static constexpr int maxLights = 8;

    ofFbo gBuffer;
    ofShader geometryShader;
    ofShader lightingShader;

    void allocate(int width, int height);
    void drawGeometry(const Scene & scene, SceneCamera & camera);
    void drawLighting(const Scene & scene, const SceneCamera & camera);
    void copyDepthToWindow();
    void drawForwardRest(const Scene & scene, SceneCamera & camera);
};
