#include "presentation/deferredRenderer.h"

#include "domain/lighting/materialLibrary.h"
#include "domain/shapes/3d/sceneObject3d.h"
#include "domain/shapes/3d/scenePrimitive3d.h"

namespace {

bool loadGeometryShader(ofShader & shader) {
    if (!shader.setupShaderFromFile(GL_VERTEX_SHADER, "shaders/gbuffer.vert")) return false;
    if (!shader.setupShaderFromFile(GL_FRAGMENT_SHADER, "shaders/gbuffer.frag")) return false;
    shader.bindDefaults();
    glBindFragDataLocation(shader.getProgram(), 0, "outAlbedo");
    glBindFragDataLocation(shader.getProgram(), 1, "outNormal");
    glBindFragDataLocation(shader.getProgram(), 2, "outPosition");
    if (!shader.linkProgram()) {
        ofLogError("DeferredRenderer") << "failed to link shaders/gbuffer.vert and gbuffer.frag";
        return false;
    }
    return true;
}

ofFloatColor primitiveAlbedo(const ScenePrimitive3d & primitive) {
    if (materialLibrary::isCustom(primitive.materialIndex)) {
        return materialLibrary::get(primitive.materialIndex).diffuse;
    }
    return ofFloatColor(primitive.color);
}

float primitiveShininess(const ScenePrimitive3d & primitive) {
    if (!materialLibrary::isCustom(primitive.materialIndex)) return 32.0f / 128.0f;
    return std::max(materialLibrary::get(primitive.materialIndex).shininess, 1.0f) / 128.0f;
}

}

void DeferredRenderer::setup() {
    if (!loadGeometryShader(geometryShader)) {
        ofLogError("DeferredRenderer") << "geometry pass unavailable";
    }
    if (!lightingShader.load("shaders/deferredLight.vert", "shaders/deferredLight.frag")) {
        ofLogError("DeferredRenderer") << "failed to load shaders/deferredLight.vert and deferredLight.frag";
    }
    allocate(ofGetWidth(), ofGetHeight());
}

void DeferredRenderer::allocate(int width, int height) {
    if (width <= 0 || height <= 0) return;

    ofFboSettings settings;
    settings.width = width;
    settings.height = height;
    settings.numColorbuffers = 3;
    settings.colorFormats = { GL_RGBA16F, GL_RGBA16F, GL_RGBA32F };
    settings.useDepth = true;
    settings.depthStencilInternalFormat = GL_DEPTH_COMPONENT24;
    settings.minFilter = GL_NEAREST;
    settings.maxFilter = GL_NEAREST;
    settings.wrapModeHorizontal = GL_CLAMP_TO_EDGE;
    settings.wrapModeVertical = GL_CLAMP_TO_EDGE;
    gBuffer.allocate(settings);
}

void DeferredRenderer::draw(const Scene & scene, SceneCamera & camera, const SkyboxViewOptions & skybox,
    SkyboxCatalog & skyboxes) {
    if (!geometryShader.isLoaded() || !lightingShader.isLoaded()) return;

    const int width = ofGetWidth();
    const int height = ofGetHeight();
    if (gBuffer.getWidth() != width || gBuffer.getHeight() != height) {
        allocate(width, height);
    }

    ofClear(31, 255);

    camera.begin();
    if (skybox.enabled && skyboxes.hasAnyLoaded()) {
        const int index = ofClamp(skybox.activeIndex, 0, static_cast<int>(skyboxes.size()) - 1);
        skyboxes.draw(static_cast<size_t>(index));
    }
    camera.end();

    drawGeometry(scene, camera);
    drawLighting(scene, camera);
    copyDepthToWindow();
    drawForwardRest(scene, camera);
}

void DeferredRenderer::drawGeometry(const Scene & scene, SceneCamera & camera) {
    gBuffer.begin();
    gBuffer.activateAllDrawBuffers();
    const ofFloatColor empty(0.0f, 0.0f, 0.0f, 0.0f);
    gBuffer.clearColorBuffer(0, empty);
    gBuffer.clearColorBuffer(1, empty);
    gBuffer.clearColorBuffer(2, empty);
    gBuffer.clearDepthBuffer(1.0f);

    camera.begin();
    ofEnableDepthTest();
    ofDisableAlphaBlending();

    for (const auto & object : scene.getObjects()) {
        if (!scene.isVisible(object.get())) continue;
        const auto * primitive = dynamic_cast<const ScenePrimitive3d *>(object.get());
        if (!primitive) continue;

        const ofFloatColor albedo = primitiveAlbedo(*primitive);
        ofPushMatrix();
        ofMultMatrix(primitive->localTransform());
        geometryShader.begin();
        geometryShader.setUniform3f("albedo", albedo.r, albedo.g, albedo.b);
        geometryShader.setUniform1f("shininess", primitiveShininess(*primitive));
        primitive->mesh().draw();
        geometryShader.end();
        ofPopMatrix();
    }

    ofDisableDepthTest();
    ofEnableAlphaBlending();
    camera.end();
    gBuffer.end();
}

void DeferredRenderer::drawLighting(const Scene & scene, const SceneCamera & camera) {
    vector<int> types;
    vector<glm::vec3> positions;
    vector<glm::vec3> directions;
    vector<glm::vec3> colors;
    vector<glm::vec3> attenuations;
    vector<float> spotCosCutoffs;
    vector<float> spotExponents;

    for (const SceneLight & light : scene.lighting.lights) {
        if (!light.enabled) continue;
        if (static_cast<int>(types.size()) >= maxLights) break;

        glm::vec3 direction = light.target - light.position;
        direction = glm::dot(direction, direction) < 1e-6f
            ? glm::vec3(0.0f, 0.0f, -1.0f)
            : glm::normalize(direction);

        const ofFloatColor color(light.color);
        types.push_back(static_cast<int>(light.type));
        positions.push_back(light.position);
        directions.push_back(direction);
        colors.push_back(glm::vec3(color.r, color.g, color.b));
        attenuations.push_back(glm::vec3(light.constant, light.linear, light.quadratic));
        spotCosCutoffs.push_back(std::cos(glm::radians(light.spotAngle)));
        spotExponents.push_back(light.spotConcentration);
    }

    lightingShader.begin();
    lightingShader.setUniformTexture("albedoTex", gBuffer.getTexture(0), 0);
    lightingShader.setUniformTexture("normalTex", gBuffer.getTexture(1), 1);
    lightingShader.setUniformTexture("positionTex", gBuffer.getTexture(2), 2);
    lightingShader.setUniform2f("viewportSize", gBuffer.getWidth(), gBuffer.getHeight());
    lightingShader.setUniform3f("cameraPosition", camera.getPosition());

    const int count = static_cast<int>(types.size());
    lightingShader.setUniform1i("lightCount", count);
    if (count > 0) {
        lightingShader.setUniform1iv("lightType", types.data(), count);
        lightingShader.setUniform3fv("lightPosition", &positions[0].x, count);
        lightingShader.setUniform3fv("lightDirection", &directions[0].x, count);
        lightingShader.setUniform3fv("lightColor", &colors[0].x, count);
        lightingShader.setUniform3fv("lightAttenuation", &attenuations[0].x, count);
        lightingShader.setUniform1fv("lightSpotCosCutoff", spotCosCutoffs.data(), count);
        lightingShader.setUniform1fv("lightSpotExponent", spotExponents.data(), count);
    }

    ofPushStyle();
    ofDisableDepthTest();
    ofSetColor(255);
    ofDrawRectangle(0, 0, gBuffer.getWidth(), gBuffer.getHeight());
    ofPopStyle();
    lightingShader.end();
}

void DeferredRenderer::copyDepthToWindow() {
    const int width = static_cast<int>(gBuffer.getWidth());
    const int height = static_cast<int>(gBuffer.getHeight());
    if (width <= 0 || height <= 0) return;

    GLint drawFramebuffer = 0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawFramebuffer);

    glBindFramebuffer(GL_READ_FRAMEBUFFER, gBuffer.getId());
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(drawFramebuffer));
    glBlitFramebuffer(0, 0, width, height, 0, height, width, 0, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(drawFramebuffer));
}

void DeferredRenderer::drawForwardRest(const Scene & scene, SceneCamera & camera) {
    camera.begin();
    scene.lighting.enableAll();
    ofEnableDepthTest();
    for (const auto & object : scene.getObjects()) {
        if (!scene.isVisible(object.get())) continue;
        if (dynamic_cast<const ScenePrimitive3d *>(object.get())) continue;
        if (!dynamic_cast<const SceneObject3d *>(object.get())) continue;
        object->render();
    }
    ofDisableDepthTest();
    scene.lighting.disableAll();
    camera.end();

    for (const auto & object : scene.getObjects()) {
        if (!scene.isVisible(object.get())) continue;
        if (dynamic_cast<const SceneObject3d *>(object.get())) continue;
        object->render();
    }
}
