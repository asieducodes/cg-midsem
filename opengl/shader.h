// shader.h - loads, compiles and links a vertex + fragment shader pair.
#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

class Shader {
public:
    GLuint id = 0;

    Shader(const std::string& vertPath, const std::string& fragPath) {
        const GLuint vs = compile(GL_VERTEX_SHADER,   readFile(vertPath), vertPath);
        const GLuint fs = compile(GL_FRAGMENT_SHADER, readFile(fragPath), fragPath);
        id = glCreateProgram();
        glAttachShader(id, vs);
        glAttachShader(id, fs);
        glLinkProgram(id);

        GLint ok = 0;
        glGetProgramiv(id, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[1024];
            glGetProgramInfoLog(id, sizeof(log), nullptr, log);
            std::cerr << "Shader link error:\n" << log << '\n';
        }
        glDeleteShader(vs);
        glDeleteShader(fs);
    }
    ~Shader() { if (id) glDeleteProgram(id); }

    void use() const { glUseProgram(id); }
    void setMat4(const char* name, const glm::mat4& m) const {
        glUniformMatrix4fv(glGetUniformLocation(id, name), 1, GL_FALSE, glm::value_ptr(m));
    }
    void setVec3(const char* name, const glm::vec3& v) const {
        glUniform3fv(glGetUniformLocation(id, name), 1, glm::value_ptr(v));
    }

private:
    static std::string readFile(const std::string& path) {
        std::ifstream f(path);
        if (!f) { std::cerr << "Cannot open shader file: " << path << '\n'; return {}; }
        std::stringstream ss;
        ss << f.rdbuf();
        return ss.str();
    }
    static GLuint compile(GLenum type, const std::string& src, const std::string& name) {
        const GLuint s = glCreateShader(type);
        const char* c = src.c_str();
        glShaderSource(s, 1, &c, nullptr);
        glCompileShader(s);
        GLint ok = 0;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[1024];
            glGetShaderInfoLog(s, sizeof(log), nullptr, log);
            std::cerr << "Shader compile error in " << name << ":\n" << log << '\n';
        }
        return s;
    }
};
