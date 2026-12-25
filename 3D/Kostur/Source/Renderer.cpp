#include "../Header/Renderer.h"
#include "../Header/Util.h" 
#include <glm/gtc/type_ptr.hpp>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Renderer::Renderer(int screenWidth, int screenHeight) {
    this->shader3D = createShader("Basic3D.vert", "Basic3D.frag");
    this->shaderHUD = createShader("Basic.vert", "Basic.frag");

    this->projectionHUD = glm::ortho(0.0f, (float)screenWidth, (float)screenHeight, 0.0f, -1.0f, 1.0f);
    this->projection3D = glm::perspective(glm::radians(45.0f), (float)screenWidth / (float)screenHeight, 0.1f, 10000.0f);
    this->view3D = glm::mat4(1.0f);

    initHUDData();
}

Renderer::~Renderer() {
    glDeleteVertexArrays(1, &quadVAO);
    glDeleteBuffers(1, &quadVBO);
    glDeleteProgram(shader3D);
    glDeleteProgram(shaderHUD);
}

void Renderer::initHUDData() {
    float vertices[] = {
        0.0f, 1.0f, 0.0f, 0.0f,
        1.0f, 0.0f, 1.0f, 1.0f,
        0.0f, 0.0f, 0.0f, 1.0f,

        0.0f, 1.0f, 0.0f, 0.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        1.0f, 0.0f, 1.0f, 1.0f
    };
    glGenVertexArrays(1, &quadVAO);
    glGenBuffers(1, &quadVBO);
    glBindVertexArray(quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);
}

// POMOĆNA FUNKCIJA ZA SLANJE MATRICA
void Renderer::Draw3DObject(unsigned int vao, int vertexCount, unsigned int textureID, glm::mat4 model, glm::vec4 color, bool useTex) {
    glUseProgram(shader3D);

    glUniform1i(glGetUniformLocation(shader3D, "uTexture"), 0);

    glUniformMatrix4fv(glGetUniformLocation(shader3D, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(shader3D, "view"), 1, GL_FALSE, glm::value_ptr(this->view3D));
    glUniformMatrix4fv(glGetUniformLocation(shader3D, "projection"), 1, GL_FALSE, glm::value_ptr(this->projection3D));
    glUniform4f(glGetUniformLocation(shader3D, "objectColor"), color.r, color.g, color.b, color.a);
    glUniform1i(glGetUniformLocation(shader3D, "useTexture"), (int)useTex);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
    glBindVertexArray(0);
}

void Renderer::DrawHUDTexture(unsigned int textureID, float x, float y, float w, float h, glm::vec4 color) {
    glUseProgram(shaderHUD);
    glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, 0.0f));
    model = glm::scale(model, glm::vec3(w, h, 1.0f));

    glUniformMatrix4fv(glGetUniformLocation(shaderHUD, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(shaderHUD, "projection"), 1, GL_FALSE, glm::value_ptr(projectionHUD));
    glUniform4f(glGetUniformLocation(shaderHUD, "uColor"), color.r, color.g, color.b, color.a);
    glUniform1i(glGetUniformLocation(shaderHUD, "useTexture"), true);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glBindVertexArray(quadVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

void Renderer::DrawHUDNumber(unsigned int fontTex, int num, float x, float y, float size) {
    std::string s = std::to_string(num);
    float currX = x;

    glUseProgram(shaderHUD);
    glUniformMatrix4fv(glGetUniformLocation(shaderHUD, "projection"), 1, GL_FALSE, glm::value_ptr(projectionHUD));
    glUniform4f(glGetUniformLocation(shaderHUD, "uColor"), 1.0f, 0.0f, 0.0f, 1.0f); 
    glUniform1i(glGetUniformLocation(shaderHUD, "useTexture"), true);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fontTex);

    for (char c : s) {
        int digit = c - '0';
        float uvStart = digit / 10.0f;
        float uvEnd = (digit + 1) / 10.0f;

        float charVerts[] = {
            currX,        y + size, uvStart, 0.0f, 
            currX + size, y,        uvEnd,   1.0f, 
            currX,        y,        uvStart, 1.0f, 
            currX,        y + size, uvStart, 0.0f, 
            currX + size, y + size, uvEnd,   0.0f, 
            currX + size, y,        uvEnd,   1.0f
        };

        unsigned int tempVAO, tempVBO;
        glGenVertexArrays(1, &tempVAO);
        glGenBuffers(1, &tempVBO);
        glBindVertexArray(tempVAO);
        glBindBuffer(GL_ARRAY_BUFFER, tempVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(charVerts), charVerts, GL_STREAM_DRAW);

        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glUniformMatrix4fv(glGetUniformLocation(shaderHUD, "model"), 1, GL_FALSE, glm::value_ptr(glm::mat4(1.0f)));
        glDrawArrays(GL_TRIANGLES, 0, 6);

        glDeleteVertexArrays(1, &tempVAO);
        glDeleteBuffers(1, &tempVBO);

        currX += size * 0.7f; 
    }
}

// --- GEOMETRIJA ---
// Temena svih trouglova idu suprotno od kazaljke na satu gledano spolja (zbog face culling-a)
void Renderer::CreateCube(unsigned int& vao, unsigned int& vbo) {
    float vertices[] = {
        // Pozicija           // Tex      // Normale
        -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,  0.0f,  0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,  0.0f,  0.0f, -1.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 0.0f,  0.0f,  0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,  0.0f,  0.0f, -1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,  0.0f,  0.0f, -1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,  0.0f,  0.0f, -1.0f,

        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,  0.0f,  0.0f,  1.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 0.0f,  0.0f,  0.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f,  0.0f,  0.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f,  0.0f,  0.0f,  1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f, 1.0f,  0.0f,  0.0f,  1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,  0.0f,  0.0f,  1.0f,

        -0.5f,  0.5f,  0.5f,  1.0f, 0.0f, -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f, -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f,  0.5f,  1.0f, 0.0f, -1.0f,  0.0f,  0.0f,

         0.5f,  0.5f,  0.5f,  1.0f, 0.0f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  0.0f, 1.0f,  1.0f,  0.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  0.0f, 1.0f,  1.0f,  0.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, 0.0f,  1.0f,  0.0f,  0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 1.0f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 0.0f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 0.0f,  0.0f, -1.0f,  0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,  0.0f, -1.0f,  0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f,  0.0f, -1.0f,  0.0f,

        -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f, 0.0f,  0.0f,  1.0f,  0.0f
    };
    glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
    glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(5 * sizeof(float))); glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

void Renderer::CreateCylinder(unsigned int& vao, unsigned int& vbo, int& vCount) {
    std::vector<float> verts;
    int segments = 20;
    for (int i = 0; i < segments; i++) {
        float t = (float)(2.0 * M_PI * i / segments);
        float nt = (float)(2.0 * M_PI * (i + 1) / segments);
        float x1 = cos(t), z1 = sin(t), x2 = cos(nt), z2 = sin(nt);
        // Wall
        verts.insert(verts.end(), { x1, -0.5f, z1, 0,0, x1, 0, z1, x2, 0.5f, z2, 1,1, x2, 0, z2, x2, -0.5f, z2, 1,0, x2, 0, z2 });
        verts.insert(verts.end(), { x1, -0.5f, z1, 0,0, x1, 0, z1, x1, 0.5f, z1, 0,1, x1, 0, z1, x2, 0.5f, z2, 1,1, x2, 0, z2 });
    }
    vCount = (int)verts.size() / 8;
    glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
    glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(5 * sizeof(float))); glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

void Renderer::CreateSphere(unsigned int& vao, unsigned int& vbo, int& vCount) {
    std::vector<float> verts;
    int stacks = 12, slices = 12;
    for (int i = 0; i < stacks; i++) {
        float p1 = (float)(M_PI * i / stacks), p2 = (float)(M_PI * (i + 1) / stacks);
        for (int j = 0; j < slices; j++) {
            float t1 = (float)(2.0 * M_PI * j / slices), t2 = (float)(2.0 * M_PI * (j + 1) / slices);
            auto addV = [&](float p, float t) {
                float x = sin(p) * cos(t), y = cos(p), z = sin(p) * sin(t);
                verts.insert(verts.end(), { x,y,z, (float)(t / (2 * M_PI)), (float)(p / M_PI), x,y,z });
                };
            addV(p1, t1); addV(p2, t2); addV(p2, t1); addV(p1, t1); addV(p1, t2); addV(p2, t2);
        }
    }
    vCount = (int)verts.size() / 8;
    glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
    glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(5 * sizeof(float))); glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}