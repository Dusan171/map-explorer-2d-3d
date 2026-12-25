#pragma once
#include <glm/glm.hpp>

const float CAMERA_LOOK_AHEAD = 1.2f; // Koliko napred kamera gleda po jedinici visine

// Kamera koja uvek gleda ukoso nadole, ka severu mape
class Camera {
public:
    explicit Camera(const glm::vec3& position) : position(position) {}

    const glm::vec3& GetPosition() const { return position; }
    void SetPosition(const glm::vec3& newPosition) { position = newPosition; }
    void SetHeight(float height) { position.y = height; }
    void Move(float dx, float dz);

    // Zadrzava kameru iznad mape ciji je centar u koordinatnom pocetku
    void ClampToMap(float halfWidth, float halfDepth);

    glm::mat4 GetView() const;
    glm::mat4 GetProjection(float aspect) const;

    // Tacka na ravni mape (y = 0) ispod date tacke ekrana
    glm::vec3 ScreenToGround(float screenX, float screenY, int screenWidth, int screenHeight) const;

private:
    glm::vec3 position;
};
