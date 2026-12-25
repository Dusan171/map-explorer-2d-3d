#include "../Header/Renderer.h"
#include "../Header/Util.h" 

Renderer::Renderer(int screenWidth, int screenHeight) {
    this->shaderProgram = createShader("Basic.vert", "Basic.frag");

    this->modelLocation = glGetUniformLocation(shaderProgram, "model");
    this->projectionLocation = glGetUniformLocation(shaderProgram, "projection");
    this->useTextureLocation = glGetUniformLocation(shaderProgram, "useTexture");
    this->colorLocation = glGetUniformLocation(shaderProgram, "uColor");

    this->projection = glm::ortho(0.0f, (float)screenWidth, (float)screenHeight, 0.0f, -1.0f, 1.0f);

    this->initRenderData();
    this->initLineData();
    this->initTextData();
}

Renderer::~Renderer() {
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &lineVAO);
    glDeleteBuffers(1, &lineVBO);
    glDeleteVertexArrays(1, &textVAO);
    glDeleteBuffers(1, &textVBO);
    glDeleteProgram(shaderProgram);
}

void Renderer::initRenderData() {
    float vertices[] = {
        // pos      // tex
        0.0f, 1.0f, 0.0f, 1.0f,
        1.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f,

        0.0f, 1.0f, 0.0f, 1.0f,
        1.0f, 1.0f, 1.0f, 1.0f,
        1.0f, 0.0f, 1.0f, 0.0f
    };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Renderer::initLineData() {
    glGenVertexArrays(1, &lineVAO);
    glGenBuffers(1, &lineVBO);

    glBindVertexArray(lineVAO);
    glBindBuffer(GL_ARRAY_BUFFER, lineVBO);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Renderer::initTextData() {
    glGenVertexArrays(1, &textVAO);
    glGenBuffers(1, &textVBO);

    glBindVertexArray(textVAO);
    glBindBuffer(GL_ARRAY_BUFFER, textVBO);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Renderer::prepareShader(const glm::mat4& model, bool useTexture, const glm::vec4& color) {
    glUseProgram(shaderProgram);
    glUniformMatrix4fv(modelLocation, 1, GL_FALSE, &model[0][0]);
    glUniformMatrix4fv(projectionLocation, 1, GL_FALSE, &projection[0][0]);
    glUniform1i(useTextureLocation, useTexture);
    glUniform4f(colorLocation, color.r, color.g, color.b, color.a);
}

void Renderer::DrawTexture(unsigned int textureID, float x, float y, float width, float height, glm::vec4 color) {
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(x, y, 0.0f));
    model = glm::scale(model, glm::vec3(width, height, 1.0f));

    prepareShader(model, textureID != 0, color); // 0 = bez teksture, samo boja

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

void Renderer::DrawLine(float x1, float y1, float x2, float y2, glm::vec3 color) {
    float vertices[] = { x1, y1, x2, y2 };

    prepareShader(glm::mat4(1.0f), false, glm::vec4(color, 1.0f));

    glBindVertexArray(lineVAO);
    glBindBuffer(GL_ARRAY_BUFFER, lineVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);

    glDrawArrays(GL_LINES, 0, 2);
    glBindVertexArray(0);
}

void Renderer::DrawNumber(unsigned int fontTexture, int number, float x, float y, float size) {
    std::string s = std::to_string(number);
    float currentX = x;

    // Sve cifre idu u jedan bafer i crtaju se jednim pozivom
    std::vector<float> vertices;
    vertices.reserve(s.size() * 6 * 4);

    for (char c : s) {
        int digit = c - '0';
        float uvStart = digit / 10.0f;
        float uvEnd = (digit + 1) / 10.0f;

        vertices.insert(vertices.end(), {
            currentX,        y,          uvStart, 0.0f,
            currentX,        y + size,   uvStart, 1.0f,
            currentX + size, y,          uvEnd,   0.0f,

            currentX,        y + size,   uvStart, 1.0f,
            currentX + size, y + size,   uvEnd,   1.0f,
            currentX + size, y,          uvEnd,   0.0f
        });

        currentX += size * 0.8f;
    }

    prepareShader(glm::mat4(1.0f), true, glm::vec4(1.0f, 0.0f, 0.0f, 1.0f)); // Crvena

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fontTexture);

    glBindVertexArray(textVAO);
    glBindBuffer(GL_ARRAY_BUFFER, textVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_DYNAMIC_DRAW);

    glDrawArrays(GL_TRIANGLES, 0, (int)(vertices.size() / 4));
    glBindVertexArray(0);
}
