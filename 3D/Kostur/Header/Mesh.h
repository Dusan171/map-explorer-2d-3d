#pragma once
#include <GL/glew.h>
#include <vector>

// Poseduje VAO i VBO i sam ih oslobadja u destruktoru.
// Mora biti unisten pre glfwTerminate(), dok OpenGL kontekst jos postoji.
class Mesh {
public:
    // attributeSizes: broj float vrednosti po atributu, redom od lokacije 0 (npr. {3, 2, 3})
    explicit Mesh(const std::vector<int>& attributeSizes);
    Mesh(const std::vector<int>& attributeSizes, const std::vector<float>& vertices);
    ~Mesh();

    // Kopiranje bi dovelo do dvostrukog brisanja, pa je dozvoljeno samo premestanje
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    // Menja sadrzaj postojeceg bafera, za geometriju koja se cesto menja
    void Update(const std::vector<float>& vertices);
    void Draw() const;

    // Osnovna tela: pozicija (3), koordinate teksture (2), normala (3)
    static Mesh CreateCube();
    static Mesh CreateCylinder();
    static Mesh CreateSphere();

private:
    unsigned int vao = 0;
    unsigned int vbo = 0;
    int floatsPerVertex = 0;
    int vertexCount = 0;

    void upload(const std::vector<float>& vertices, GLenum usage);
};
