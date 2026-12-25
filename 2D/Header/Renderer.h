#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <string>
#include <vector>

class Renderer {
public:
    // Konstruktor: Prima sirinu i visinu ekrana da namesti matricu
    Renderer(int screenWidth, int screenHeight);

    // Destruktor: Cisti memoriju
    ~Renderer();

    // Renderer poseduje OpenGL objekte, pa ne sme da se kopira
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Funkcije za crtanje koje pozivamo iz klase Application
    void DrawTexture(unsigned int textureID, float x, float y, float width, float height, glm::vec4 color = glm::vec4(1.0f));
    void DrawLine(float x1, float y1, float x2, float y2, glm::vec3 color);
    void DrawNumber(unsigned int fontTexture, int number, float x, float y, float size);

private:
    // Interni podaci koje Application ne mora da vidi
    unsigned int shaderProgram;
    unsigned int VAO, VBO;         // Za teksture
    unsigned int lineVAO, lineVBO; // Za linije
    unsigned int textVAO, textVBO; // Za brojeve
    glm::mat4 projection;          // Matrica projekcije

    // Lokacije uniformi, procitane jednom pri pokretanju
    int modelLocation;
    int projectionLocation;
    int useTextureLocation;
    int colorLocation;

    // Interna inicijalizacija
    void initRenderData();
    void initLineData();
    void initTextData();

    // Ukljucuje sejder i postavlja uniforme zajednicke za sva crtanja
    void prepareShader(const glm::mat4& model, bool useTexture, const glm::vec4& color);
};
