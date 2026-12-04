// Minimal OpenGL 4.6 core-profile template: draws a spinning 3D cube in the center of the window.
#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <glm/ext/matrix_clip_space.hpp> // glm::perspective
#include <glm/ext/matrix_transform.hpp>  // glm::lookAt, glm::rotate
#include <glm/gtc/type_ptr.hpp>          // glm::value_ptr
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <array>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {

constexpr int kWidth = 800;
constexpr int kHeight = 600;

constexpr const char* kVertexShader = R"glsl(
#version 460 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aColor;

layout(location = 0) uniform mat4 uMvp; // projection * view * model

out vec3 vColor;

void main() {
    vColor = aColor;
    gl_Position = uMvp * vec4(aPos, 1.0);
}
)glsl";

constexpr const char* kFragmentShader = R"glsl(
#version 460 core
in vec3 vColor;
out vec4 fragColor;

void main() {
    fragColor = vec4(vColor, 1.0);
}
)glsl";

struct Vertex {
    glm::vec3 position;
    glm::vec3 color;
};

// A unit cube centered on the origin. Each face gets its own 4 vertices so it can have a
// solid color: 6 faces x 4 vertices, drawn as 6 faces x 2 triangles x 3 indices.
struct Face {
    glm::vec3 normal, u, v; // u x v == normal, so corners below wind counter-clockwise from outside
    glm::vec3 color;
};

constexpr std::array<Face, 6> kFaces{{
    {{ 1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.90f, 0.30f, 0.30f}}, // +X red
    {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}, {0.30f, 0.90f, 0.90f}}, // -X cyan
    {{ 0, 1, 0}, {0, 0, 1}, {1, 0, 0}, {0.30f, 0.90f, 0.30f}}, // +Y green
    {{ 0,-1, 0}, {1, 0, 0}, {0, 0, 1}, {0.90f, 0.30f, 0.90f}}, // -Y magenta
    {{ 0, 0, 1}, {1, 0, 0}, {0, 1, 0}, {0.30f, 0.45f, 0.95f}}, // +Z blue
    {{ 0, 0,-1}, {0, 1, 0}, {1, 0, 0}, {0.95f, 0.85f, 0.30f}}, // -Z yellow
}};

struct CubeMesh {
    std::array<Vertex, 24> vertices;
    std::array<GLuint, 36> indices;
};

constexpr CubeMesh buildCube() {
    CubeMesh mesh{};
    constexpr float corners[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    for (GLuint f = 0; f < kFaces.size(); ++f) {
        const Face& face = kFaces[f];
        for (GLuint c = 0; c < 4; ++c) {
            const glm::vec3 p = face.normal + corners[c][0] * face.u + corners[c][1] * face.v;
            mesh.vertices[f * 4 + c] = {0.5f * p, face.color};
        }
        const GLuint base = f * 4;
        const GLuint quad[6] = {base, base + 1, base + 2, base, base + 2, base + 3};
        for (GLuint i = 0; i < 6; ++i) mesh.indices[f * 6 + i] = quad[i];
    }
    return mesh;
}

const CubeMesh kCube = buildCube();

constexpr float kRadiansPerSecond = 1.0f;

void glfwErrorCallback(int code, const char* description) {
    std::cerr << "GLFW error " << code << ": " << description << '\n';
}

void framebufferSizeCallback(GLFWwindow*, int width, int height) {
    glViewport(0, 0, width, height);
}

void GLAPIENTRY glDebugCallback(GLenum, GLenum type, GLuint, GLenum severity, GLsizei,
                                const GLchar* message, const void*) {
    if (severity == GL_DEBUG_SEVERITY_NOTIFICATION) return;
    std::cerr << (type == GL_DEBUG_TYPE_ERROR ? "GL ERROR: " : "GL: ") << message << '\n';
}

GLuint compileShader(GLenum stage, const char* source) {
    GLuint shader = glCreateShader(stage);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint length = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<size_t>(length), '\0');
        glGetShaderInfoLog(shader, length, nullptr, log.data());
        std::cerr << "Shader compile error:\n" << log << '\n';
    }
    return shader;
}

GLuint createProgram(const char* vertexSource, const char* fragmentSource) {
    GLuint vs = compileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentSource);

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint length = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<size_t>(length), '\0');
        glGetProgramInfoLog(program, length, nullptr, log.data());
        std::cerr << "Program link error:\n" << log << '\n';
    }
    return program;
}

} // namespace

int main() {
    glfwSetErrorCallback(glfwErrorCallback);
    if (!glfwInit()) return EXIT_FAILURE;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#ifndef NDEBUG
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(kWidth, kHeight, "OpenGL 4.6 Cube", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // vsync

    if (!gladLoadGL(glfwGetProcAddress)) {
        std::cerr << "Failed to load OpenGL functions\n";
        glfwTerminate();
        return EXIT_FAILURE;
    }
    std::cout << "OpenGL " << glGetString(GL_VERSION) << " on " << glGetString(GL_RENDERER) << '\n';

    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageCallback(glDebugCallback, nullptr);

    int fbWidth = 0, fbHeight = 0;
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    glViewport(0, 0, fbWidth, fbHeight);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    // Vertex + index buffers and vertex array, using direct state access (GL 4.5+).
    GLuint vbo = 0, ebo = 0;
    glCreateBuffers(1, &vbo);
    glNamedBufferStorage(vbo, sizeof(kCube.vertices), kCube.vertices.data(), 0);
    glCreateBuffers(1, &ebo);
    glNamedBufferStorage(ebo, sizeof(kCube.indices), kCube.indices.data(), 0);

    GLuint vao = 0;
    glCreateVertexArrays(1, &vao);
    glVertexArrayVertexBuffer(vao, 0, vbo, 0, sizeof(Vertex));
    glVertexArrayElementBuffer(vao, ebo);

    glEnableVertexArrayAttrib(vao, 0);
    glVertexArrayAttribFormat(vao, 0, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, position));
    glVertexArrayAttribBinding(vao, 0, 0);

    glEnableVertexArrayAttrib(vao, 1);
    glVertexArrayAttribFormat(vao, 1, 3, GL_FLOAT, GL_FALSE, offsetof(Vertex, color));
    glVertexArrayAttribBinding(vao, 1, 0);

    glEnable(GL_DEPTH_TEST); // nearer faces hide farther ones
    glEnable(GL_CULL_FACE);  // skip faces pointing away from the camera

    GLuint program = createProgram(kVertexShader, kFragmentShader);

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, GLFW_TRUE);

        glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
        const float aspect = fbHeight > 0 ? static_cast<float>(fbWidth) / static_cast<float>(fbHeight) : 1.0f;
        const float angle = static_cast<float>(glfwGetTime()) * kRadiansPerSecond;

        // Spin around a tilted axis so three faces are visible at once.
        const glm::mat4 model = glm::rotate(glm::mat4(1.0f), angle, glm::normalize(glm::vec3(1.0f, 1.0f, 0.3f)));
        const glm::mat4 view = glm::lookAt(glm::vec3(0.0f, 0.0f, 3.0f),  // camera position
                                           glm::vec3(0.0f),               // looking at the origin
                                           glm::vec3(0.0f, 1.0f, 0.0f));  // up direction
        const glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);
        const glm::mat4 mvp = projection * view * model;
        glProgramUniformMatrix4fv(program, 0, 1, GL_FALSE, glm::value_ptr(mvp));

        glUseProgram(program);
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(kCube.indices.size()), GL_UNSIGNED_INT, nullptr);

        glfwSwapBuffers(window);
    }

    glDeleteProgram(program);
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);
    glfwDestroyWindow(window);
    glfwTerminate();
    return EXIT_SUCCESS;
}
