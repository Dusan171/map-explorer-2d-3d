#include "../Header/Camera.h"

#include <glm/gtc/matrix_transform.hpp>

namespace {
    const float FIELD_OF_VIEW = 45.0f;
    const float NEAR_PLANE = 10.0f; // Premala vrednost kvari preciznost dubine
    const float FAR_PLANE = 30000.0f;
    const glm::vec3 DIRECTION(0.0f, -1.0f, -CAMERA_LOOK_AHEAD);
}

void Camera::Move(float dx, float dz) {
    position.x += dx;
    position.z += dz;
}

void Camera::ClampToMap(float halfWidth, float halfDepth) {
    position.x = glm::clamp(position.x, -halfWidth, halfWidth);
    // Kamera gleda ukoso napred, pa sme iza donje ivice mape da bi se ta ivica videla
    float lookAhead = position.y * CAMERA_LOOK_AHEAD;
    position.z = glm::clamp(position.z, -halfDepth, halfDepth + lookAhead);
}

glm::mat4 Camera::GetView() const {
    return glm::lookAt(position, position + DIRECTION, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 Camera::GetProjection(float aspect) const {
    return glm::perspective(glm::radians(FIELD_OF_VIEW), aspect, NEAR_PLANE, FAR_PLANE);
}

glm::vec3 Camera::ScreenToGround(float screenX, float screenY, int screenWidth, int screenHeight) const {
    // Ekran -> normalizovane koordinate (-1 do 1)
    float x = (2.0f * screenX) / screenWidth - 1.0f;
    float y = 1.0f - (2.0f * screenY) / screenHeight;

    // Normalizovane koordinate -> tacka u svetu, na dalekoj ravni
    glm::mat4 inverseViewProjection = glm::inverse(GetProjection((float)screenWidth / screenHeight) * GetView());
    glm::vec4 worldPos = inverseViewProjection * glm::vec4(x, y, 1.0f, 1.0f);
    worldPos /= worldPos.w;

    // Presek zraka iz kamere sa ravni y = 0
    glm::vec3 rayDirection = glm::normalize(glm::vec3(worldPos) - position);
    float t = -position.y / rayDirection.y;
    return position + t * rayDirection;
}
