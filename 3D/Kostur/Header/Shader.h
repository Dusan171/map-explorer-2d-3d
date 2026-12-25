#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <string>
#include <unordered_map>

// Poseduje sejder program i pamti lokacije uniformi
class Shader {
public:
    Shader(const char* vertexPath, const char* fragmentPath);
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void Use() const;
    unsigned int GetId() const { return program; }

    // Pre poziva sejder mora biti ukljucen sa Use()
    void SetInt(const std::string& name, int value);
    void SetVec3(const std::string& name, const glm::vec3& value);
    void SetVec4(const std::string& name, const glm::vec4& value);
    void SetMat4(const std::string& name, const glm::mat4& value);

private:
    unsigned int program;
    std::unordered_map<std::string, int> locations;

    // Lokacija se trazi od OpenGL-a samo prvi put
    int getLocation(const std::string& name);
};
