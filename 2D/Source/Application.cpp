#include "../Header/Application.h"
#include "../Header/Util.h"

#include <cmath>
#include <iostream>

// KONSTANTE
namespace {
    const float MAP_WIDTH = 2000.0f;   // Dimenzije mape u pikselima slike mapa.png
    const float MAP_HEIGHT = 1000.0f;
    const float MAP_PIXELS_PER_UNIT = 3.0f; // Zajednicka razmera za hodanje i merenje
    const float MAP_SCALE_WALK = 3.0f;
    const float MOVE_SPEED = 300.0f;

    const float PIN_SIZE = 50.0f;
    const float ICON_SIZE = 64.0f;
    const float ICON_RIGHT_OFFSET = 100.0f;
    const float ICON_TOP = 20.0f;

    const float POINT_SIZE = 10.0f;
    const float POINT_CLICK_RADIUS = 20.0f;
    const glm::vec4 POINT_COLOR(0.0f, 0.0f, 0.0f, 1.0f);
    const glm::vec3 LINE_COLOR(1.0f, 0.0f, 0.0f);
}

Application::~Application() {
    // OpenGL resursi moraju da se oslobode pre gasenja konteksta
    if (renderer) {
        const unsigned int textures[] = { mapTexture, pinTexture, playerIconTexture, measureIconTexture, fontTexture };
        glDeleteTextures(5, textures);
        renderer.reset();
    }
    glfwTerminate(); // Unistava i prozor i kursor
}

int Application::Run() {
    if (!initWindow()) return -1;
    loadResources();

    double lastFrame = glfwGetTime();
    while (!glfwWindowShouldClose(window))
    {
        double currentFrame = glfwGetTime();
        float deltaTime = (float)(currentFrame - lastFrame);
        lastFrame = currentFrame;

        processInput(deltaTime);
        render();

        glfwSwapBuffers(window); // Ceka osvezavanje monitora (VSync)
        glfwPollEvents();
    }
    return 0;
}

bool Application::initWindow() {
    if (!glfwInit()) {
        endProgram("GLFW init failed");
        return false;
    }

    GLFWmonitor* primaryMonitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(primaryMonitor);
    screenWidth = mode->width;
    screenHeight = mode->height;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window = glfwCreateWindow(screenWidth, screenHeight, "Projekat Mapa", primaryMonitor, NULL);
    if (window == NULL) {
        endProgram("Failed to create window");
        return false;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // VSync: FPS prati monitor, bez trosenja procesora u praznoj petlji

    if (glewInit() != GLEW_OK) {
        endProgram("GLEW init failed");
        return false;
    }

    // Callback je staticki, pa preko ovog pokazivaca dolazi do objekta
    glfwSetWindowUserPointer(window, this);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);

    glViewport(0, 0, screenWidth, screenHeight);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    return true;
}

void Application::loadResources() {
    renderer = std::make_unique<Renderer>(screenWidth, screenHeight);

    mapTexture = loadImageToTexture("mapa.png");
    pinTexture = loadImageToTexture("pin.png");
    playerIconTexture = loadImageToTexture("player_icon.png");
    measureIconTexture = loadImageToTexture("measure_icon.png");
    fontTexture = loadImageToTexture("font.png");

    glfwSetCursor(window, loadImageToCursor("compass.png"));
}

// ULAZ
void Application::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;

    double x, y;
    glfwGetCursorPos(window, &x, &y);

    Application* app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    app->onLeftClick((float)x, (float)y);
}

void Application::onLeftClick(float x, float y) {
    // Klik na ikonicu menja mod
    float iconX = screenWidth - ICON_RIGHT_OFFSET;
    if (x >= iconX && x <= iconX + ICON_SIZE && y >= ICON_TOP && y <= ICON_TOP + ICON_SIZE) {
        toggleMode();
        return;
    }

    if (!isMeasuringMode) return;

    // Klik na postojecu tacku je brise, a klik na prazno mesto dodaje novu
    bool deleted = false;
    for (size_t i = 0; i < measurePoints.size(); i++) {
        float dx = x - measurePoints[i].x;
        float dy = y - measurePoints[i].y;
        if (std::sqrt(dx * dx + dy * dy) < POINT_CLICK_RADIUS) {
            measurePoints.erase(measurePoints.begin() + i);
            deleted = true;
            break;
        }
    }
    if (!deleted) measurePoints.push_back({ x, y });

    updateMeasuredDistance();
}

void Application::processInput(float deltaTime) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // Mod se menja jednom po pritisku, a ne u svakom frejmu dok je taster dole
    bool modeKeyDown = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
    if (modeKeyDown && !modeKeyPressed) toggleMode();
    modeKeyPressed = modeKeyDown;

    if (isMeasuringMode) return;

    glm::vec2 direction(0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) direction.y -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) direction.y += 1.0f;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) direction.x -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) direction.x += 1.0f;

    // Normalizacija: dijagonalno kretanje je iste brzine kao pravo
    if (glm::length(direction) > 0.0f) direction = glm::normalize(direction);

    float oldX = mapOffsetX;
    float oldY = mapOffsetY;
    float velocity = MOVE_SPEED * deltaTime;

    // Igrac ne moze da izadje van mape
    mapOffsetX = glm::clamp(mapOffsetX + direction.x * velocity, 0.0f, MAP_WIDTH);
    mapOffsetY = glm::clamp(mapOffsetY + direction.y * velocity, 0.0f, MAP_HEIGHT);

    float dx = mapOffsetX - oldX;
    float dy = mapOffsetY - oldY;
    totalDistanceWalked += std::sqrt(dx * dx + dy * dy) / MAP_PIXELS_PER_UNIT;
}

void Application::toggleMode() {
    isMeasuringMode = !isMeasuringMode;
    std::cout << "Promena moda: " << (isMeasuringMode ? "Merenje" : "Hodanje") << std::endl;
}

// MERENJE
void Application::updateMeasuredDistance() {
    // Pikseli ekrana se prevode u piksele mape, da rezultat ne zavisi od rezolucije
    float screenToMapX = MAP_WIDTH / screenWidth;
    float screenToMapY = MAP_HEIGHT / screenHeight;

    totalDistanceMeasured = 0.0f;
    for (size_t i = 1; i < measurePoints.size(); i++) {
        float dx = (measurePoints[i].x - measurePoints[i - 1].x) * screenToMapX;
        float dy = (measurePoints[i].y - measurePoints[i - 1].y) * screenToMapY;
        totalDistanceMeasured += std::sqrt(dx * dx + dy * dy) / MAP_PIXELS_PER_UNIT;
    }
}

// CRTANJE
void Application::render() {
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (isMeasuringMode) renderMeasuringMode();
    else renderWalkingMode();

    renderer->DrawTexture(isMeasuringMode ? measureIconTexture : playerIconTexture,
        screenWidth - ICON_RIGHT_OFFSET, ICON_TOP, ICON_SIZE, ICON_SIZE);
    renderer->DrawNumber(fontTexture, (int)(isMeasuringMode ? totalDistanceMeasured : totalDistanceWalked), 20.0f, 20.0f, 40.0f);
}

void Application::renderWalkingMode() {
    float centerX = screenWidth / 2.0f;
    float centerY = screenHeight / 2.0f;

    // Igrac je uvek u centru ekrana, a mapa se pomera ispod njega
    renderer->DrawTexture(mapTexture, centerX - mapOffsetX * MAP_SCALE_WALK, centerY - mapOffsetY * MAP_SCALE_WALK,
        MAP_WIDTH * MAP_SCALE_WALK, MAP_HEIGHT * MAP_SCALE_WALK);
    renderer->DrawTexture(pinTexture, centerX - PIN_SIZE / 2, centerY - PIN_SIZE, PIN_SIZE, PIN_SIZE);
}

void Application::renderMeasuringMode() {
    renderer->DrawTexture(mapTexture, 0.0f, 0.0f, (float)screenWidth, (float)screenHeight);

    for (size_t i = 0; i < measurePoints.size(); i++) {
        const Point& p = measurePoints[i];
        renderer->DrawTexture(0, p.x - POINT_SIZE / 2, p.y - POINT_SIZE / 2, POINT_SIZE, POINT_SIZE, POINT_COLOR);
        if (i > 0) {
            const Point& previous = measurePoints[i - 1];
            renderer->DrawLine(previous.x, previous.y, p.x, p.y, LINE_COLOR);
        }
    }
}
