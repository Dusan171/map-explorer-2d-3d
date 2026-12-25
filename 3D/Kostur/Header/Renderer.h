#pragma once
#include <glm/glm.hpp>
#include <vector>

#include "Camera.h"
#include "Mesh.h"
#include "Shader.h"

const int MAX_PIN_LIGHTS = 20; // Mora biti isto kao velicina niza pinLights u Basic3D.frag

class Renderer {
public:
    Renderer(int screenWidth, int screenHeight);

    // 3D scena: kamera i svetla se postavljaju jednom po frejmu, pre crtanja objekata
    void SetCamera(const Camera& camera, float aspect);
    void SetLight(const glm::vec3& position, const glm::vec3& color);
    void SetPinLights(const std::vector<glm::vec3>& positions);
    void Draw3DObject(const Mesh& mesh, unsigned int textureID, const glm::mat4& model, const glm::vec4& color, bool useTex);

    // 2D Metode (HUD)
    void DrawHUDTexture(unsigned int textureID, float x, float y, float w, float h, const glm::vec4& color = glm::vec4(1.0f));
    void DrawHUDNumber(unsigned int fontTex, int num, float x, float y, float size);

    const Shader& GetShader3D() const { return shader3D; }

private:
    // Clanovi sami oslobadjaju svoje OpenGL resurse, pa destruktor nije potreban
    Shader shader3D;
    Shader shaderHUD;
    Mesh quad; // Za HUD teksture
    Mesh text; // Za HUD brojeve, sadrzaj se menja
    glm::mat4 projectionHUD;

    void prepareHUD(unsigned int textureID, const glm::mat4& model, const glm::vec4& color);
};
