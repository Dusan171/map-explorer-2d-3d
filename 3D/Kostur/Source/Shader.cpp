#include "../Header/Shader.h"
#include "../Header/Util.h"

#include <glm/gtc/type_ptr.hpp>

Shader::Shader(const char* vertexPath, const char* fragmentPath)
    : program(createShader(vertexPath, fragmentPath)) {
}

Shader::~Shader() {
    glDeleteProgram(program);
}

void Shader::Use() const {
    glUseProgram(program);
}

void Shader::SetInt(const std::string& name, int value) {
    glUniform1i(getLocation(name), value);
}

void Shader::SetVec3(const std::string& name, const glm::vec3& value) {
    glUniform3fv(getLocation(name), 1, glm::value_ptr(value));
}

void Shader::SetVec4(const std::string& name, const glm::vec4& value) {
    glUniform4fv(getLocation(name), 1, glm::value_ptr(value));
}

void Shader::SetMat4(const std::string& name, const glm::mat4& value) {
    glUniformMatrix4fv(getLocation(name), 1, GL_FALSE, glm::value_ptr(value));
}

int Shader::getLocation(const std::string& name) {
    auto found = locations.find(name);
    if (found != locations.end()) return found->second;

    int location = glGetUniformLocation(program, name.c_str());
    locations[name] = location;
    return location;
}
