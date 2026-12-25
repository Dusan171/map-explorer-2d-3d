#include "../Header/Mesh.h"

#include <cmath>
#include <utility>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace {
    const std::vector<int> SOLID_ATTRIBUTES = { 3, 2, 3 }; // Pozicija, tekstura, normala
}

Mesh::Mesh(const std::vector<int>& attributeSizes) {
    for (int size : attributeSizes) floatsPerVertex += size;

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    size_t offset = 0;
    for (size_t i = 0; i < attributeSizes.size(); i++) {
        glVertexAttribPointer((GLuint)i, attributeSizes[i], GL_FLOAT, GL_FALSE,
            (GLsizei)(floatsPerVertex * sizeof(float)), (void*)(offset * sizeof(float)));
        glEnableVertexAttribArray((GLuint)i);
        offset += attributeSizes[i];
    }
    glBindVertexArray(0);
}

Mesh::Mesh(const std::vector<int>& attributeSizes, const std::vector<float>& vertices)
    : Mesh(attributeSizes) {
    upload(vertices, GL_STATIC_DRAW);
}

Mesh::~Mesh() {
    // Posle premestanja su oba 0, a OpenGL brisanje nule ignorise
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
}

Mesh::Mesh(Mesh&& other) noexcept
    : vao(std::exchange(other.vao, 0)), vbo(std::exchange(other.vbo, 0)),
      floatsPerVertex(other.floatsPerVertex), vertexCount(std::exchange(other.vertexCount, 0)) {
}

Mesh& Mesh::operator=(Mesh&& other) noexcept {
    std::swap(vao, other.vao);
    std::swap(vbo, other.vbo);
    std::swap(floatsPerVertex, other.floatsPerVertex);
    std::swap(vertexCount, other.vertexCount);
    return *this;
}

void Mesh::Update(const std::vector<float>& vertices) {
    upload(vertices, GL_DYNAMIC_DRAW);
}

void Mesh::Draw() const {
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
    glBindVertexArray(0);
}

void Mesh::upload(const std::vector<float>& vertices, GLenum usage) {
    vertexCount = (int)vertices.size() / floatsPerVertex;
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), usage);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

Mesh Mesh::CreateCube() {
    // Temena svih trouglova idu suprotno od kazaljke na satu gledano spolja (zbog face culling-a)
    std::vector<float> vertices = {
        // Pozicija           // Tex      // Normale
        -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,  0.0f,  0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,  0.0f,  0.0f, -1.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 0.0f,  0.0f,  0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,  0.0f,  0.0f, -1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,  0.0f,  0.0f, -1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,  0.0f,  0.0f, -1.0f,

        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,  0.0f,  0.0f,  1.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 0.0f,  0.0f,  0.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f,  0.0f,  0.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f,  0.0f,  0.0f,  1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f, 1.0f,  0.0f,  0.0f,  1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,  0.0f,  0.0f,  1.0f,

        -0.5f,  0.5f,  0.5f,  1.0f, 0.0f, -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f, -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f,  0.5f,  1.0f, 0.0f, -1.0f,  0.0f,  0.0f,

         0.5f,  0.5f,  0.5f,  1.0f, 0.0f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  0.0f, 1.0f,  1.0f,  0.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  0.0f, 1.0f,  1.0f,  0.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, 0.0f,  1.0f,  0.0f,  0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 1.0f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 0.0f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 0.0f,  0.0f, -1.0f,  0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,  0.0f, -1.0f,  0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 1.0f,  0.0f, -1.0f,  0.0f,

        -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f, 0.0f,  0.0f,  1.0f,  0.0f
    };
    return Mesh(SOLID_ATTRIBUTES, vertices);
}

Mesh Mesh::CreateCylinder() {
    std::vector<float> verts;
    int segments = 20;
    for (int i = 0; i < segments; i++) {
        float t = (float)(2.0 * M_PI * i / segments);
        float nt = (float)(2.0 * M_PI * (i + 1) / segments);
        float x1 = std::cos(t), z1 = std::sin(t), x2 = std::cos(nt), z2 = std::sin(nt);
        // Wall
        verts.insert(verts.end(), { x1, -0.5f, z1, 0,0, x1, 0, z1, x2, 0.5f, z2, 1,1, x2, 0, z2, x2, -0.5f, z2, 1,0, x2, 0, z2 });
        verts.insert(verts.end(), { x1, -0.5f, z1, 0,0, x1, 0, z1, x1, 0.5f, z1, 0,1, x1, 0, z1, x2, 0.5f, z2, 1,1, x2, 0, z2 });
    }
    return Mesh(SOLID_ATTRIBUTES, verts);
}

Mesh Mesh::CreateSphere() {
    std::vector<float> verts;
    int stacks = 12, slices = 12;
    for (int i = 0; i < stacks; i++) {
        float p1 = (float)(M_PI * i / stacks), p2 = (float)(M_PI * (i + 1) / stacks);
        for (int j = 0; j < slices; j++) {
            float t1 = (float)(2.0 * M_PI * j / slices), t2 = (float)(2.0 * M_PI * (j + 1) / slices);
            auto addV = [&](float p, float t) {
                float x = std::sin(p) * std::cos(t), y = std::cos(p), z = std::sin(p) * std::sin(t);
                verts.insert(verts.end(), { x,y,z, (float)(t / (2 * M_PI)), (float)(p / M_PI), x,y,z });
                };
            addV(p1, t1); addV(p2, t2); addV(p2, t1); addV(p1, t1); addV(p1, t2); addV(p2, t2);
        }
    }
    return Mesh(SOLID_ATTRIBUTES, verts);
}
