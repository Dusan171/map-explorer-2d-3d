#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "../Header/Renderer.h"
#include "../Header/Util.h"

#include <iostream>
#include <vector>

// KONSTANTE
const float MAP_SCALE_WALK = 3.0f;
const float PIN_SIZE = 50.0f;
const float ICON_SIZE = 64.0f;
const float MOVE_SPEED = 300.0f;
unsigned int infoTexture;

struct Point { float x, y; };

// GLOBALNE PROMENLJIVE 
Renderer* renderer = nullptr;

float mapOffsetX = 1000.0f; 
float mapOffsetY = 500.0f;
float totalDistanceWalked = 0.0f;
float totalDistanceMeasured = 0.0f;
bool isMeasuringMode = false;

std::vector<Point> measurePoints;

// Teksture
unsigned int mapTexture;
unsigned int pinTexture;
unsigned int playerIconTexture;
unsigned int measureIconTexture;
unsigned int fontTexture;

// Vreme
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// INPUT LOGIKA 
void processInput(GLFWwindow* window, int mapWidth, int mapHeight, int screenWidth, int screenHeight) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    static bool rKeyPressed = false; 
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        if (!rKeyPressed) {
            isMeasuringMode = !isMeasuringMode;
            std::cout << "Taster R -> Promena moda: " << (isMeasuringMode ? "Merenje" : "Hodanje") << std::endl;
            rKeyPressed = true;
        }
    }
    else {
        rKeyPressed = false; 
    }

    if (!isMeasuringMode) {
        float velocity = MOVE_SPEED * deltaTime;
        float oldX = mapOffsetX;
        float oldY = mapOffsetY;

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) mapOffsetY -= velocity;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) mapOffsetY += velocity;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) mapOffsetX -= velocity;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) mapOffsetX += velocity;

        float dx = mapOffsetX - oldX;
        float dy = mapOffsetY - oldY;
        totalDistanceWalked += sqrt(dx * dx + dy * dy) / MAP_SCALE_WALK;
    }
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);

    int screenWidth, screenHeight;
    glfwGetWindowSize(window, &screenWidth, &screenHeight);

    float iconX = screenWidth - 100.0f;
    float iconY = 20.0f;

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        if (xpos >= iconX && xpos <= (iconX + ICON_SIZE) &&
            ypos >= iconY && ypos <= (iconY + ICON_SIZE)) {
            isMeasuringMode = !isMeasuringMode;
            std::cout << "Promena moda." << std::endl;
            return;
        }
    }

    if (isMeasuringMode && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        bool deleted = false;
        for (int i = 0; i < measurePoints.size(); i++) {
            float dx = (float)xpos - measurePoints[i].x;
            float dy = (float)ypos - measurePoints[i].y;
            if (sqrt(dx * dx + dy * dy) < 20.0f) {
                measurePoints.erase(measurePoints.begin() + i);
                deleted = true;
                break;
            }
        }
        if (!deleted) measurePoints.push_back({ (float)xpos, (float)ypos });

        totalDistanceMeasured = 0.0f;
        if (measurePoints.size() > 1) {
            for (size_t i = 0; i < measurePoints.size() - 1; i++) {
                float dx = measurePoints[i + 1].x - measurePoints[i].x;
                float dy = measurePoints[i + 1].y - measurePoints[i].y;
                totalDistanceMeasured += sqrt(dx * dx + dy * dy);
            }
        }
    }
}

int main()
{
    if (!glfwInit()) return endProgram("GLFW init failed");

    GLFWmonitor* primaryMonitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(primaryMonitor);

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, "Projekat Mapa", primaryMonitor, NULL);
    if (window == NULL) return endProgram("Failed to create window");
    glfwMakeContextCurrent(window);

    if (glewInit() != GLEW_OK) return endProgram("GLEW init failed");

    glViewport(0, 0, mode->width, mode->height);
    glfwSetMouseButtonCallback(window, mouse_button_callback);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    renderer = new Renderer(mode->width, mode->height);

    mapTexture = loadImageToTexture("mapa.png");
    pinTexture = loadImageToTexture("pin.png");
    playerIconTexture = loadImageToTexture("player_icon.png");
    measureIconTexture = loadImageToTexture("measure_icon.png");
    fontTexture = loadImageToTexture("font.png");
    infoTexture = loadImageToTexture("info.png");

    GLFWcursor* compassCursor = loadImageToCursor("compass.png");
    glfwSetCursor(window, compassCursor);

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        if (deltaTime < 1.0f / 75.0f) continue;
        lastFrame = currentFrame;

        processInput(window, 2000, 1000, mode->width, mode->height);

        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        if (!isMeasuringMode) {
            float centerX = mode->width / 2.0f;
            float centerY = mode->height / 2.0f;
            float drawMapX = centerX - mapOffsetX * MAP_SCALE_WALK;
            float drawMapY = centerY - mapOffsetY * MAP_SCALE_WALK;

            renderer->DrawTexture(mapTexture, drawMapX, drawMapY, 2000 * MAP_SCALE_WALK, 1000 * MAP_SCALE_WALK);
            renderer->DrawTexture(pinTexture, centerX - PIN_SIZE / 2, centerY - PIN_SIZE, PIN_SIZE, PIN_SIZE);
            renderer->DrawTexture(playerIconTexture, mode->width - 100, 20, ICON_SIZE, ICON_SIZE);
            renderer->DrawNumber(fontTexture, (int)totalDistanceWalked, 20, 20, 40);

        }
        else {
            renderer->DrawTexture(mapTexture, 0, 0, mode->width, mode->height);

            for (size_t i = 0; i < measurePoints.size(); i++) {
                renderer->DrawTexture(0, measurePoints[i].x - 5, measurePoints[i].y - 5, 10, 10, glm::vec4(1.0f));
                if (i > 0) {
                    renderer->DrawLine(measurePoints[i - 1].x, measurePoints[i - 1].y, measurePoints[i].x, measurePoints[i].y, glm::vec3(1.0f, 0.0f, 0.0f));
                }
            }
            renderer->DrawTexture(measureIconTexture, mode->width - 100, 20, ICON_SIZE, ICON_SIZE);
            renderer->DrawNumber(fontTexture, (int)totalDistanceMeasured, 20, 20, 40);
        }

        renderer->DrawTexture(infoTexture, 0, mode->height - 100, 300, 100, glm::vec4(1.0f, 1.0f, 1.0f, 0.5f));

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    delete renderer;
    glfwTerminate();
    return 0;
}