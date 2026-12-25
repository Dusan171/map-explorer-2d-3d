#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <vector>
#include "../Header/Renderer.h"
#include "../Header/Util.h"

const float MAP_SIZE = 2500.0f;
const float FPS_LIMIT = 1.0f / 75.0f;

Renderer* renderer = nullptr;
bool isMeasuringMode = false;
bool depthTest = true;
bool faceCulling = false;

// Kamera i Igrač
glm::vec3 cameraPos = glm::vec3(0.0f, 900.0f, 900.0f);
glm::vec3 cameraPosMeasuring = glm::vec3(0.0f, 1500.0f, 1000.0f); 
glm::vec3 playerPos = glm::vec3(0.0f, 0.0f, 0.0f);
float playerRotation = 0.0f;
float totalDistance = 0.0f;

struct Pin { glm::vec3 pos; };
std::vector<Pin> pins;

unsigned int texMap, texFont, texIconWalk, texIconMeasure, texInfo;

void processInput(GLFWwindow* window, float dt) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);

    // KRETANJE KAMERE STRELICAMA 
    float camSpeed = 1200.0f * dt;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)    cameraPos.z -= camSpeed;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)  cameraPos.z += camSpeed;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)  cameraPos.x -= camSpeed;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) cameraPos.x += camSpeed;

    // KRETANJE IGRAČA WASD 
    if (!isMeasuringMode) {
        glm::vec3 move(0.0f);
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) move.z -= 1.0f;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) move.z += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) move.x -= 1.0f;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) move.x += 1.0f;

        if (glm::length(move) > 0) {
            move = glm::normalize(move) * 500.0f * dt;
            glm::vec3 oldPos = playerPos;
            playerPos += move;
            playerPos.x = glm::clamp(playerPos.x, -2450.0f, 2450.0f);
            playerPos.z = glm::clamp(playerPos.z, -2450.0f, 2450.0f);

            glm::vec3 actualMove = playerPos - oldPos;
            float actualLength = glm::length(actualMove);

            if (actualLength > 0.001f) {
                cameraPos.x += actualMove.x;
                cameraPos.z += actualMove.z;
                playerRotation = glm::degrees(atan2(actualMove.x, actualMove.z));
                totalDistance += actualLength * 0.01f;
            }
        }
    }

    // OGRANIČENJE IVICAMA MAPE (Clamp)
    cameraPos.x = glm::clamp(cameraPos.x, -MAP_SIZE, MAP_SIZE);
    cameraPos.z = glm::clamp(cameraPos.z, -MAP_SIZE, MAP_SIZE);
    cameraPos.y = isMeasuringMode ? 1800.0f : 800.0f;

    // PROMENA REŽIMA (Taster R) 
    static bool keys[5] = { false };
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS && !keys[0]) {
        if (!isMeasuringMode) {
            isMeasuringMode = true;
            cameraPos = cameraPosMeasuring; 
        }
        else {
            cameraPosMeasuring = cameraPos; 
            isMeasuringMode = false;
            cameraPos = playerPos + glm::vec3(0.0f, 900.0f, 900.0f);
        }
        keys[0] = true;
    }
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_RELEASE) keys[0] = false;
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        int w, h; glfwGetWindowSize(window, &w, &h);

        // KLIK NA IKONICU 
        if (xpos >= w - 100 && xpos <= w - 20 && ypos >= 20 && ypos <= 100) {
            if (!isMeasuringMode) {
                isMeasuringMode = true;
                cameraPos = cameraPosMeasuring;
            }
            else {
                cameraPosMeasuring = cameraPos;
                isMeasuringMode = false;
                cameraPos = playerPos + glm::vec3(0.0f, 800.0f, 800.0f);
            }
            return;
        }

        // DODAVANJE PINA 
        if (isMeasuringMode) {
            float x = (2.0f * (float)xpos) / w - 1.0f;
            float y = 1.0f - (2.0f * (float)ypos) / h;

            glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)w / h, 0.1f, 30000.0f);
            glm::mat4 invVP = glm::inverse(proj * renderer->GetView3D());
            glm::vec4 worldPos = invVP * glm::vec4(x, y, 1.0f, 1.0f);
            worldPos /= worldPos.w;

            glm::vec3 rayDir = glm::normalize(glm::vec3(worldPos) - cameraPos);
            float t = -cameraPos.y / rayDir.y;
            glm::vec3 hitPoint = cameraPos + t * rayDir;

            if (hitPoint.x >= -2500.0f && hitPoint.x <= 2500.0f && hitPoint.z >= -2500.0f && hitPoint.z <= 2500.0f) {
                bool deleted = false;
                for (size_t i = 0; i < pins.size(); i++) {
                    if (glm::distance(hitPoint, pins[i].pos) < 60.0f) {
                        pins.erase(pins.begin() + i);
                        deleted = true;
                        break;
                    }
                }
                if (!deleted) pins.push_back({ hitPoint });
            }
        }
    }
}

void drawHumanoid(unsigned int vao, glm::vec3 pos, float rotation, Renderer* renderer) {
    glm::mat4 base = glm::translate(glm::mat4(1.0f), pos + glm::vec3(0, 5, 0)); 
    base = glm::rotate(base, glm::radians(rotation), glm::vec3(0, 1, 0));

    // TRUP 
    glm::mat4 torsoM = glm::translate(base, glm::vec3(0, 35, 0)); 
    torsoM = glm::scale(torsoM, glm::vec3(20, 30, 12)); 
    renderer->Draw3DObject(vao, 36, 0, torsoM, glm::vec4(0.0f, 0.2f, 0.5f, 1.0f), false);

    // GLAVA 
    glm::mat4 headM = glm::translate(base, glm::vec3(0, 55, 0)); 
    headM = glm::scale(headM, glm::vec3(12, 12, 12)); 
    renderer->Draw3DObject(vao, 36, 0, headM, glm::vec4(1.0f, 0.8f, 0.6f, 1.0f), false);

    // LEVA NOGA 
    glm::mat4 legLM = glm::translate(base, glm::vec3(-5, 10, 0)); 
    legLM = glm::scale(legLM, glm::vec3(7, 20, 7));
    renderer->Draw3DObject(vao, 36, 0, legLM, glm::vec4(0.1f, 0.1f, 0.1f, 1.0f), false);

    // DESNA NOGA 
    glm::mat4 legRM = glm::translate(base, glm::vec3(5, 10, 0)); 
    legRM = glm::scale(legRM, glm::vec3(7, 20, 7));
    renderer->Draw3DObject(vao, 36, 0, legRM, glm::vec4(0.1f, 0.1f, 0.1f, 1.0f), false);

    // LEVA RUKA 
    glm::mat4 armLM = glm::translate(base, glm::vec3(-14, 35, 0)); 
    armLM = glm::scale(armLM, glm::vec3(6, 25, 6));
    renderer->Draw3DObject(vao, 36, 0, armLM, glm::vec4(0.0f, 0.2f, 0.5f, 1.0f), false);

    // DESNA RUKA 
    glm::mat4 armRM = glm::translate(base, glm::vec3(14, 35, 0)); 
    armRM = glm::scale(armRM, glm::vec3(6, 25, 6));
    renderer->Draw3DObject(vao, 36, 0, armRM, glm::vec4(0.0f, 0.2f, 0.5f, 1.0f), false);
}

int main() {
    if (!glfwInit()) return -1;
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, "3D Mapa Projekat", monitor, NULL);
    glfwMakeContextCurrent(window);
    glewInit();

    renderer = new Renderer(mode->width, mode->height);
    glfwSetMouseButtonCallback(window, mouse_button_callback);

    unsigned int cubeVAO, cubeVBO, cylVAO, cylVBO, sphVAO, sphVBO;
    int cylCount, sphCount;
    Renderer::CreateCube(cubeVAO, cubeVBO);
    Renderer::CreateCylinder(cylVAO, cylVBO, cylCount);
    Renderer::CreateSphere(sphVAO, sphVBO, sphCount);

    texMap = loadImageToTexture("mapa.png");
    texFont = loadImageToTexture("font.png");
    texIconWalk = loadImageToTexture("player_icon.png");
    texIconMeasure = loadImageToTexture("measure_icon.png");
    texInfo = loadImageToTexture("info.png");

    float lastFrame = 0.0f;
    while (!glfwWindowShouldClose(window)) {
        float currentFrame = glfwGetTime();
        float dt = currentFrame - lastFrame;
        if (dt < FPS_LIMIT) continue;
        lastFrame = currentFrame;

        processInput(window, dt);

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (depthTest) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
        if (faceCulling) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);

        // --- KAMERA ---
        glm::vec3 lookTarget = cameraPos + glm::vec3(0.0f, -1.0f, -1.2f);
        renderer->SetView3D(glm::lookAt(cameraPos, lookTarget, glm::vec3(0, 1, 0)));
        renderer->SetProjection3D(glm::perspective(glm::radians(45.0f), (float)width / height, 0.1f, 30000.0f));

        // --- SVETLO ---
        unsigned int s3d = renderer->getShader3D();
        glUseProgram(s3d);
        glUniform3f(glGetUniformLocation(s3d, "lightPos"), 0.0f, 3000.0f, 500.0f);
        glUniform3f(glGetUniformLocation(s3d, "lightColor"), 1.0f, 1.0f, 1.0f);
        glUniform3f(glGetUniformLocation(s3d, "viewPos"), cameraPos.x, cameraPos.y, cameraPos.z);

        if (isMeasuringMode) {
            for (int i = 0; i < (int)pins.size() && i < 20; i++) {
                std::string name = "pinLights[" + std::to_string(i) + "]";
                glUniform3f(glGetUniformLocation(s3d, name.c_str()), pins[i].pos.x, 35.0f, pins[i].pos.z);
            }
            glUniform1i(glGetUniformLocation(s3d, "pinCount"), (int)pins.size());
        }
        else {
            glUniform1i(glGetUniformLocation(s3d, "pinCount"), 0);
        }

        // --- CRTANJE ---
        glm::mat4 mMap = glm::translate(glm::mat4(1.0f), glm::vec3(0, -10, 0)) * glm::scale(glm::mat4(1.0f), glm::vec3(5000.0f, 20.0f, 5000.0f));
        renderer->Draw3DObject(cubeVAO, 36, texMap, mMap, glm::vec4(1.0f), true);

        float measureDist = 0.0f;

        if (!isMeasuringMode) {
            drawHumanoid(cubeVAO, playerPos, playerRotation, renderer);
        }
        else {
            for (size_t i = 0; i < pins.size(); i++) {
                renderer->Draw3DObject(cylVAO, cylCount, 0, glm::translate(glm::mat4(1.0f), pins[i].pos + glm::vec3(0, 15, 0)) * glm::scale(glm::mat4(1.0f), glm::vec3(5, 40, 5)), glm::vec4(0.7, 0.7, 0.7, 1), false);
                renderer->Draw3DObject(sphVAO, sphCount, 0, glm::translate(glm::mat4(1.0f), pins[i].pos + glm::vec3(0, 35, 0)) * glm::scale(glm::mat4(1.0f), glm::vec3(12, 12, 12)), glm::vec4(1, 0, 0, 1), false);

                if (i > 0) {
                    glm::vec3 p1 = pins[i - 1].pos; glm::vec3 p2 = pins[i].pos;
                    float d = glm::distance(p1, p2);
                    measureDist += d * 0.02f;
                    glm::mat4 mLine = glm::translate(glm::mat4(1.0f), (p1 + p2) * 0.5f + glm::vec3(0, 2, 0));
                    mLine = glm::rotate(mLine, atan2(p2.x - p1.x, p2.z - p1.z), glm::vec3(0, 1, 0));
                    renderer->Draw3DObject(cubeVAO, 36, 0, mLine * glm::scale(glm::mat4(1.0f), glm::vec3(8, 3, d)), glm::vec4(1, 0, 0, 1), false);
                }
            }
        }

        glDisable(GL_DEPTH_TEST);
        renderer->DrawHUDTexture(isMeasuringMode ? texIconMeasure : texIconWalk, width - 100, 20, 80, 80);
        renderer->DrawHUDNumber(texFont, (int)(isMeasuringMode ? measureDist : totalDistance), 20, 20, 40);
        renderer->DrawHUDTexture(texInfo, 20, height - 100, 320, 80, glm::vec4(1, 1, 1, 0.6f));
        glEnable(GL_DEPTH_TEST);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}