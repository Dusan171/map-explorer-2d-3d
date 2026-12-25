#pragma once
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <memory>
#include <vector>

#include "Renderer.h"

// Drzi celo stanje aplikacije: prozor, teksture, igraca i tacke merenja
class Application {
public:
    Application() = default;
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    // Pokrece aplikaciju; vraca izlazni kod programa
    int Run();

private:
    struct Point { float x, y; };

    // Inicijalizacija
    bool initWindow();
    void loadResources();

    // Ulaz
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    void onLeftClick(float x, float y);
    void processInput(float deltaTime);
    void toggleMode();

    // Merenje i crtanje
    void updateMeasuredDistance();
    void render();
    void renderWalkingMode();
    void renderMeasuringMode();

    GLFWwindow* window = nullptr;
    std::unique_ptr<Renderer> renderer;
    int screenWidth = 0;
    int screenHeight = 0;

    // Teksture
    unsigned int mapTexture = 0;
    unsigned int pinTexture = 0;
    unsigned int playerIconTexture = 0;
    unsigned int measureIconTexture = 0;
    unsigned int fontTexture = 0;

    // Hodanje
    float mapOffsetX = 1000.0f;
    float mapOffsetY = 500.0f;
    float totalDistanceWalked = 0.0f;

    // Merenje
    bool isMeasuringMode = false;
    bool modeKeyPressed = false;
    float totalDistanceMeasured = 0.0f;
    std::vector<Point> measurePoints;
};
