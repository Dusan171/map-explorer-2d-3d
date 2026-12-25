#include "../Header/Renderer.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <string>

namespace {
    const std::vector<int> HUD_ATTRIBUTES = { 2, 2 }; // Pozicija, tekstura

    const std::vector<float> QUAD_VERTICES = {
        0.0f, 1.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 1.0f, 1.0f,
        0.0f, 0.0f, 0.0f, 1.0f,

        0.0f, 1.0f, 0.0f, 0.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        1.0f, 0.0f, 1.0f, 1.0f
    };
}

Renderer::Renderer(int screenWidth, int screenHeight)
    : shader3D("Basic3D.vert", "Basic3D.frag"),
      shaderHUD("Basic.vert", "Basic.frag"),
      quad(HUD_ATTRIBUTES, QUAD_VERTICES),
      text(HUD_ATTRIBUTES),
      projectionHUD(glm::ortho(0.0f, (float)screenWidth, (float)screenHeight, 0.0f, -1.0f, 1.0f)) {
}

// --- 3D SCENA ---
void Renderer::SetCamera(const Camera& camera, float aspect) {
    shader3D.Use();
    shader3D.SetMat4("view", camera.GetView());
    shader3D.SetMat4("projection", camera.GetProjection(aspect));
}

void Renderer::SetLight(const glm::vec3& position, const glm::vec3& color) {
    shader3D.Use();
    shader3D.SetVec3("lightPos", position);
    shader3D.SetVec3("lightColor", color);
}

void Renderer::SetPinLights(const std::vector<glm::vec3>& positions) {
    // Sejder ima mesta za MAX_PIN_LIGHTS svetala, visak se ignorise
    int count = std::min((int)positions.size(), MAX_PIN_LIGHTS);

    shader3D.Use();
    shader3D.SetInt("pinCount", count);
    for (int i = 0; i < count; i++) {
        shader3D.SetVec3("pinLights[" + std::to_string(i) + "]", positions[i]);
    }
}

void Renderer::Draw3DObject(const Mesh& mesh, unsigned int textureID, const glm::mat4& model, const glm::vec4& color, bool useTex) {
    shader3D.Use();
    shader3D.SetInt("uTexture", 0);
    shader3D.SetMat4("model", model);
    shader3D.SetVec4("objectColor", color);
    shader3D.SetInt("useTexture", useTex);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    mesh.Draw();
}

// --- HUD ---
void Renderer::prepareHUD(unsigned int textureID, const glm::mat4& model, const glm::vec4& color) {
    shaderHUD.Use();
    shaderHUD.SetMat4("model", model);
    shaderHUD.SetMat4("projection", projectionHUD);
    shaderHUD.SetVec4("uColor", color);
    shaderHUD.SetInt("useTexture", true);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
}

void Renderer::DrawHUDTexture(unsigned int textureID, float x, float y, float w, float h, const glm::vec4& color) {
    glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, 0.0f));
    model = glm::scale(model, glm::vec3(w, h, 1.0f));

    prepareHUD(textureID, model, color);
    quad.Draw();
}

void Renderer::DrawHUDNumber(unsigned int fontTex, int num, float x, float y, float size) {
    std::string s = std::to_string(num);
    float currX = x;

    // Sve cifre idu u jedan bafer i crtaju se jednim pozivom
    std::vector<float> vertices;
    vertices.reserve(s.size() * 6 * 4);

    for (char c : s) {
        int digit = c - '0';
        float uvStart = digit / 10.0f;
        float uvEnd = (digit + 1) / 10.0f;

        vertices.insert(vertices.end(), {
            currX,        y + size, uvStart, 0.0f,
            currX + size, y,        uvEnd,   1.0f,
            currX,        y,        uvStart, 1.0f,
            currX,        y + size, uvStart, 0.0f,
            currX + size, y + size, uvEnd,   0.0f,
            currX + size, y,        uvEnd,   1.0f
        });

        currX += size * 0.7f;
    }
    text.Update(vertices);

    prepareHUD(fontTex, glm::mat4(1.0f), glm::vec4(1.0f, 0.0f, 0.0f, 1.0f));
    text.Draw();
}
