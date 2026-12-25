#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <memory>
#include <vector>
#include "../Header/Camera.h"
#include "../Header/Mesh.h"
#include "../Header/Renderer.h"
#include "../Header/Util.h"

// Mapa zadrzava odnos stranica slike mapa.png (2000x1000)
const float MAP_WIDTH = 5000.0f;
const float MAP_DEPTH = 2500.0f;
const float MAP_HALF_WIDTH = MAP_WIDTH / 2.0f;
const float MAP_HALF_DEPTH = MAP_DEPTH / 2.0f;
const float PLAYER_MARGIN = 50.0f; // Najmanji razmak igraca od ivice mape

const float DISTANCE_SCALE = 0.01f; // Zajednicka razmera za hodanje i merenje

const float CAMERA_HEIGHT_WALK = 800.0f;
const float CAMERA_HEIGHT_MEASURE = 1800.0f;
const float CAMERA_FOLLOW_DISTANCE = 900.0f; // Koliko je kamera iza igraca

std::unique_ptr<Renderer> renderer;
bool isMeasuringMode = false;
bool depthTest = true;
bool faceCulling = true;

// Kamera i Igrač
Camera camera(glm::vec3(0.0f, CAMERA_HEIGHT_WALK, CAMERA_FOLLOW_DISTANCE));
glm::vec3 cameraPosMeasuring = glm::vec3(0.0f, CAMERA_HEIGHT_MEASURE, CAMERA_HEIGHT_MEASURE * CAMERA_LOOK_AHEAD); // Gleda u centar mape
glm::vec3 playerPos = glm::vec3(0.0f, 0.0f, 0.0f);
float playerRotation = 0.0f;
float totalDistance = 0.0f;

struct Pin { glm::vec3 pos; };
std::vector<Pin> pins;

unsigned int texMap, texFont, texIconWalk, texIconMeasure;

// Menja rezim i pamti polozaj kamere za merenje
void toggleMode() {
    if (!isMeasuringMode) {
        isMeasuringMode = true;
        camera.SetPosition(cameraPosMeasuring);
    }
    else {
        cameraPosMeasuring = camera.GetPosition();
        isMeasuringMode = false;
        camera.SetPosition(playerPos + glm::vec3(0.0f, CAMERA_HEIGHT_WALK, CAMERA_FOLLOW_DISTANCE));
    }
}

void processInput(GLFWwindow* window, float dt) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);

    // KRETANJE KAMERE STRELICAMA 
    float camSpeed = 1200.0f * dt;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)    camera.Move(0.0f, -camSpeed);
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)  camera.Move(0.0f, camSpeed);
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)  camera.Move(-camSpeed, 0.0f);
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) camera.Move(camSpeed, 0.0f);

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
            playerPos.x = glm::clamp(playerPos.x, -MAP_HALF_WIDTH + PLAYER_MARGIN, MAP_HALF_WIDTH - PLAYER_MARGIN);
            playerPos.z = glm::clamp(playerPos.z, -MAP_HALF_DEPTH + PLAYER_MARGIN, MAP_HALF_DEPTH - PLAYER_MARGIN);

            glm::vec3 actualMove = playerPos - oldPos;
            float actualLength = glm::length(actualMove);

            if (actualLength > 0.001f) {
                camera.Move(actualMove.x, actualMove.z);
                playerRotation = glm::degrees(atan2(actualMove.x, actualMove.z));
                totalDistance += actualLength * DISTANCE_SCALE;
            }
        }
    }

    // OGRANIČENJE IVICAMA MAPE (Clamp)
    camera.SetHeight(isMeasuringMode ? CAMERA_HEIGHT_MEASURE : CAMERA_HEIGHT_WALK);
    camera.ClampToMap(MAP_HALF_WIDTH, MAP_HALF_DEPTH);

    // PROMENA REŽIMA (Taster R) 
    static bool keys[5] = { false };
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS && !keys[0]) {
        toggleMode();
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
            toggleMode();
            return;
        }

        // DODAVANJE PINA 
        if (isMeasuringMode) {
            glm::vec3 hitPoint = camera.ScreenToGround((float)xpos, (float)ypos, w, h);

            if (std::abs(hitPoint.x) <= MAP_HALF_WIDTH && std::abs(hitPoint.z) <= MAP_HALF_DEPTH) {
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

void drawHumanoid(const Mesh& cube, glm::vec3 pos, float rotation) {
    glm::mat4 base = glm::translate(glm::mat4(1.0f), pos + glm::vec3(0, 5, 0)); 
    base = glm::rotate(base, glm::radians(rotation), glm::vec3(0, 1, 0));

    // TRUP 
    glm::mat4 torsoM = glm::translate(base, glm::vec3(0, 35, 0)); 
    torsoM = glm::scale(torsoM, glm::vec3(20, 30, 12)); 
    renderer->Draw3DObject(cube, 0, torsoM, glm::vec4(0.0f, 0.2f, 0.5f, 1.0f), false);

    // GLAVA 
    glm::mat4 headM = glm::translate(base, glm::vec3(0, 55, 0)); 
    headM = glm::scale(headM, glm::vec3(12, 12, 12)); 
    renderer->Draw3DObject(cube, 0, headM, glm::vec4(1.0f, 0.8f, 0.6f, 1.0f), false);

    // LEVA NOGA 
    glm::mat4 legLM = glm::translate(base, glm::vec3(-5, 10, 0)); 
    legLM = glm::scale(legLM, glm::vec3(7, 20, 7));
    renderer->Draw3DObject(cube, 0, legLM, glm::vec4(0.1f, 0.1f, 0.1f, 1.0f), false);

    // DESNA NOGA 
    glm::mat4 legRM = glm::translate(base, glm::vec3(5, 10, 0)); 
    legRM = glm::scale(legRM, glm::vec3(7, 20, 7));
    renderer->Draw3DObject(cube, 0, legRM, glm::vec4(0.1f, 0.1f, 0.1f, 1.0f), false);

    // LEVA RUKA 
    glm::mat4 armLM = glm::translate(base, glm::vec3(-14, 35, 0)); 
    armLM = glm::scale(armLM, glm::vec3(6, 25, 6));
    renderer->Draw3DObject(cube, 0, armLM, glm::vec4(0.0f, 0.2f, 0.5f, 1.0f), false);

    // DESNA RUKA 
    glm::mat4 armRM = glm::translate(base, glm::vec3(14, 35, 0)); 
    armRM = glm::scale(armRM, glm::vec3(6, 25, 6));
    renderer->Draw3DObject(cube, 0, armRM, glm::vec4(0.0f, 0.2f, 0.5f, 1.0f), false);
}

// Ucitava resurse i vrti glavnu petlju. Mesh objekti se unistavaju na izlasku iz funkcije,
// dok OpenGL kontekst jos postoji.
void runLoop(GLFWwindow* window) {
    Mesh cube = Mesh::CreateCube();
    Mesh cylinder = Mesh::CreateCylinder();
    Mesh sphere = Mesh::CreateSphere();

    texMap = loadImageToTexture("mapa.png", true);
    texFont = loadImageToTexture("font.png");
    texIconWalk = loadImageToTexture("player_icon.png");
    texIconMeasure = loadImageToTexture("measure_icon.png");

    double lastFrame = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width == 0 || height == 0) {
            // Prozor je minimizovan (npr. Alt+Tab): nema sta da se crta, a odnos stranica bi bio 0/0
            glfwWaitEvents();
            lastFrame = glfwGetTime(); // Vreme provedeno u pozadini se ne racuna u kretanje
            continue;
        }

        double currentFrame = glfwGetTime();
        float dt = (float)(currentFrame - lastFrame);
        lastFrame = currentFrame;

        processInput(window, dt);

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (depthTest) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
        if (faceCulling) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glViewport(0, 0, width, height);

        // --- KAMERA ---
        renderer->SetCamera(camera, (float)width / height);

        // --- SVETLO ---
        renderer->SetLight(glm::vec3(0.0f, 3000.0f, 500.0f), glm::vec3(1.0f));

        // Svi pinovi se crtaju, ali svetli samo prvih MAX_PIN_LIGHTS
        std::vector<glm::vec3> pinLights;
        if (isMeasuringMode) {
            for (const Pin& pin : pins) pinLights.push_back(glm::vec3(pin.pos.x, 35.0f, pin.pos.z));
        }
        renderer->SetPinLights(pinLights);

        // --- CRTANJE ---
        glm::mat4 mMap = glm::translate(glm::mat4(1.0f), glm::vec3(0, -10, 0)) * glm::scale(glm::mat4(1.0f), glm::vec3(MAP_WIDTH, 20.0f, MAP_DEPTH));
        renderer->Draw3DObject(cube, texMap, mMap, glm::vec4(1.0f), true);

        float measureDist = 0.0f;

        if (!isMeasuringMode) {
            drawHumanoid(cube, playerPos, playerRotation);
        }
        else {
            for (size_t i = 0; i < pins.size(); i++) {
                renderer->Draw3DObject(cylinder, 0, glm::translate(glm::mat4(1.0f), pins[i].pos + glm::vec3(0, 15, 0)) * glm::scale(glm::mat4(1.0f), glm::vec3(5, 40, 5)), glm::vec4(0.7, 0.7, 0.7, 1), false);
                renderer->Draw3DObject(sphere, 0, glm::translate(glm::mat4(1.0f), pins[i].pos + glm::vec3(0, 35, 0)) * glm::scale(glm::mat4(1.0f), glm::vec3(12, 12, 12)), glm::vec4(1, 0, 0, 1), false);

                if (i > 0) {
                    glm::vec3 p1 = pins[i - 1].pos; glm::vec3 p2 = pins[i].pos;
                    float d = glm::distance(p1, p2);
                    measureDist += d * DISTANCE_SCALE;
                    glm::mat4 mLine = glm::translate(glm::mat4(1.0f), (p1 + p2) * 0.5f + glm::vec3(0, 2, 0));
                    mLine = glm::rotate(mLine, atan2(p2.x - p1.x, p2.z - p1.z), glm::vec3(0, 1, 0));
                    renderer->Draw3DObject(cube, 0, mLine * glm::scale(glm::mat4(1.0f), glm::vec3(8, 3, d)), glm::vec4(1, 0, 0, 1), false);
                }
            }
        }

        glDisable(GL_DEPTH_TEST);
        renderer->DrawHUDTexture(isMeasuringMode ? texIconMeasure : texIconWalk, width - 100.0f, 20.0f, 80.0f, 80.0f);
        renderer->DrawHUDNumber(texFont, (int)(isMeasuringMode ? measureDist : totalDistance), 20, 20, 40);
        glEnable(GL_DEPTH_TEST);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    const unsigned int textures[] = { texMap, texFont, texIconWalk, texIconMeasure };
    glDeleteTextures(4, textures);
}

int main() {
    if (!glfwInit()) return endProgram("GLFW init failed");
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, "3D Mapa Projekat", monitor, NULL);
    if (window == NULL) return endProgram("Failed to create window");
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // VSync: FPS prati monitor, bez trosenja procesora u praznoj petlji

    if (glewInit() != GLEW_OK) return endProgram("GLEW init failed");

    renderer = std::make_unique<Renderer>(mode->width, mode->height);
    glfwSetMouseButtonCallback(window, mouse_button_callback);

    runLoop(window);

    // OpenGL resursi moraju da se oslobode pre gasenja konteksta
    renderer.reset();
    glfwTerminate();
    return 0;
}
