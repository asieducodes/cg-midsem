// sphere_mesh.h - builds a unit-radius UV sphere as an indexed TRIANGLE mesh.
//
// The sphere is sliced into 'stacks' horizontal rings (latitude) and 'sectors'
// vertical slices (longitude). Each (stack, sector) cell is split into two
// triangles. A single unit-sphere mesh is uploaded once; every scene sphere
// reuses it with its own model matrix (translate * scale(radius)).
#pragma once
#include <glad/glad.h>
#include <cmath>
#include <vector>

class SphereMesh {
public:
    GLuint vao = 0, vbo = 0, ebo = 0;
    GLsizei indexCount = 0;

    SphereMesh(unsigned stacks = 32, unsigned sectors = 64) {
        const float kPi = 3.14159265358979323846f;
        std::vector<float> vertices;      // x, y, z per vertex
        std::vector<unsigned> indices;    // 3 per triangle

        for (unsigned i = 0; i <= stacks; ++i) {
            const float phi = kPi * float(i) / float(stacks);          // 0 (top) .. pi (bottom)
            const float y = std::cos(phi), r = std::sin(phi);
            for (unsigned j = 0; j <= sectors; ++j) {
                const float theta = 2.0f * kPi * float(j) / float(sectors);
                vertices.push_back(r * std::cos(theta));
                vertices.push_back(y);
                vertices.push_back(r * std::sin(theta));
            }
        }

        for (unsigned i = 0; i < stacks; ++i) {
            for (unsigned j = 0; j < sectors; ++j) {
                const unsigned k1 = i * (sectors + 1) + j;   // current ring
                const unsigned k2 = k1 + sectors + 1;        // next ring
                if (i != 0)          { indices.insert(indices.end(), {k1, k2, k1 + 1}); }
                if (i != stacks - 1) { indices.insert(indices.end(), {k1 + 1, k2, k2 + 1}); }
            }
        }
        indexCount = static_cast<GLsizei>(indices.size());

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ebo);

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned), indices.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
        glEnableVertexAttribArray(0);
        glBindVertexArray(0);
    }
    ~SphereMesh() {
        glDeleteBuffers(1, &vbo);
        glDeleteBuffers(1, &ebo);
        glDeleteVertexArrays(1, &vao);
    }

    void draw() const {
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }
};
