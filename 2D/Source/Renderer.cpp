#include "../Header/Renderer.h"
#include "../Header/Util.h" 

Renderer::Renderer(int screenWidth, int screenHeight) {
    this->shaderProgram = createShader("Basic.vert", "Basic.frag");

    this->projection = glm::ortho(0.0f, (float)screenWidth, (float)screenHeight, 0.0f, -1.0f, 1.0f);

    this->initRenderData();

    this->lineVAO = 0;
    this->lineVBO = 0;
}

Renderer::~Renderer() {
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    if (lineVAO != 0) {
        glDeleteVertexArrays(1, &lineVAO);
        glDeleteBuffers(1, &lineVBO);
    }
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

void Renderer::DrawTexture(unsigned int textureID, float x, float y, float width, float height, glm::vec4 color) {
    glUseProgram(shaderProgram);

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(x, y, 0.0f));
    model = glm::scale(model, glm::vec3(width, height, 1.0f));

    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, &model[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, &projection[0][0]);

    glUniform1i(glGetUniformLocation(shaderProgram, "useTexture"), textureID != 0); // 0 = bez teksture, samo boja
    glUniform4f(glGetUniformLocation(shaderProgram, "uColor"), color.r, color.g, color.b, color.a);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

void Renderer::DrawLine(float x1, float y1, float x2, float y2, glm::vec3 color) {
    float vertices[] = { x1, y1, x2, y2 };

    if (lineVAO == 0) {
        glGenVertexArrays(1, &lineVAO);
        glGenBuffers(1, &lineVBO);
    }

    glBindVertexArray(lineVAO);
    glBindBuffer(GL_ARRAY_BUFFER, lineVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glUseProgram(shaderProgram);
    glm::mat4 model = glm::mat4(1.0f);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, &model[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, &projection[0][0]);
    glUniform1i(glGetUniformLocation(shaderProgram, "useTexture"), false);
    glUniform4f(glGetUniformLocation(shaderProgram, "uColor"), color.r, color.g, color.b, 1.0f);

    glDrawArrays(GL_LINES, 0, 2);
    glBindVertexArray(0);
}

void Renderer::DrawNumber(unsigned int fontTexture, int number, float x, float y, float size) {
    std::string s = std::to_string(number);
    float currentX = x;

    glUseProgram(shaderProgram);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fontTexture);

    glUniform1i(glGetUniformLocation(shaderProgram, "useTexture"), true);
    glUniform4f(glGetUniformLocation(shaderProgram, "uColor"), 1.0f, 0.0f, 0.0f, 1.0f); // Crvena

    glm::mat4 model = glm::mat4(1.0f);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, &model[0][0]);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, &projection[0][0]);

    for (char& c : s) {
        int digit = c - '0';
        float uvStart = digit / 10.0f;
        float uvEnd = (digit + 1) / 10.0f;

        float vertices[] = {
            currentX,        y,          uvStart, 0.0f,
            currentX,        y + size,   uvStart, 1.0f,
            currentX + size, y,          uvEnd,   0.0f,

            currentX,        y + size,   uvStart, 1.0f,
            currentX + size, y + size,   uvEnd,   1.0f,
            currentX + size, y,          uvEnd,   0.0f
        };

        unsigned int charVAO, charVBO;
        glGenVertexArrays(1, &charVAO);
        glGenBuffers(1, &charVBO);
        glBindVertexArray(charVAO);
        glBindBuffer(GL_ARRAY_BUFFER, charVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);

        glDrawArrays(GL_TRIANGLES, 0, 6);

        glDeleteBuffers(1, &charVBO);
        glDeleteVertexArrays(1, &charVAO);

        currentX += size * 0.8f;
    }
    glBindVertexArray(0);
}