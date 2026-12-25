#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <string>

class Renderer {
public:
    Renderer(int screenWidth, int screenHeight);
    ~Renderer();

    // 3D Metode
    void Draw3DObject(unsigned int vao, int vertexCount, unsigned int textureID, glm::mat4 model, glm::vec4 color, bool useTex);

    // 2D Metode (HUD)
    void DrawHUDTexture(unsigned int textureID, float x, float y, float w, float h, glm::vec4 color = glm::vec4(1.0f));
    void DrawHUDNumber(unsigned int fontTex, int num, float x, float y, float size);

    // Setteri za matrice i šejder
    void SetProjection3D(glm::mat4 proj) { projection3D = proj; }
    void SetView3D(glm::mat4 view) { view3D = view; }
    unsigned int getShader3D() { return shader3D; }


    glm::mat4 GetView3D() { return view3D; }

    // Statičke metode za generisanje geometrije 
    static void CreateCube(unsigned int& vao, unsigned int& vbo);
    static void CreateCylinder(unsigned int& vao, unsigned int& vbo, int& vCount);
    static void CreateSphere(unsigned int& vao, unsigned int& vbo, int& vCount);

private:
    unsigned int shader3D, shaderHUD;
    unsigned int quadVAO, quadVBO; 
    glm::mat4 projection3D, view3D, projectionHUD;

    void initHUDData();
};