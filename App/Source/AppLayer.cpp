#include "AppLayer.h"

#include "Core/Application.h"

#include "Core/Renderer/Shader.h"

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/ext/matrix_clip_space.hpp> // glm::perspective
#include <glm/ext/matrix_transform.hpp>  // glm::lookAt, glm::rotate
#include <glm/gtc/type_ptr.hpp>          // glm::value_ptr

#include <array>
#include <print>

namespace {

	constexpr float s_RadiansPerSecond = 1.0f;

	struct Vertex
	{
		glm::vec3 Position;
		glm::vec3 Color;
	};

	// A unit cube centered on the origin. Each face gets its own 4 vertices so it can have a
	// solid color: 6 faces x 4 vertices, drawn as 6 faces x 2 triangles x 3 indices.
	struct Face
	{
		glm::vec3 Normal, U, V; // U x V == Normal, so corners below wind counter-clockwise from outside
		glm::vec3 Color;
	};

	constexpr std::array<Face, 6> s_Faces{{
		{ {  1,  0,  0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 0.90f, 0.30f, 0.30f } }, // +X red
		{ { -1,  0,  0 }, { 0, 0, 1 }, { 0, 1, 0 }, { 0.30f, 0.90f, 0.90f } }, // -X cyan
		{ {  0,  1,  0 }, { 0, 0, 1 }, { 1, 0, 0 }, { 0.30f, 0.90f, 0.30f } }, // +Y green
		{ {  0, -1,  0 }, { 1, 0, 0 }, { 0, 0, 1 }, { 0.90f, 0.30f, 0.90f } }, // -Y magenta
		{ {  0,  0,  1 }, { 1, 0, 0 }, { 0, 1, 0 }, { 0.30f, 0.45f, 0.95f } }, // +Z blue
		{ {  0,  0, -1 }, { 0, 1, 0 }, { 1, 0, 0 }, { 0.95f, 0.85f, 0.30f } }, // -Z yellow
	}};

	struct CubeMesh
	{
		std::array<Vertex, 24> Vertices;
		std::array<GLuint, 36> Indices;
	};

	constexpr CubeMesh BuildCube()
	{
		CubeMesh mesh{};
		constexpr float corners[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
		for (GLuint f = 0; f < s_Faces.size(); ++f)
		{
			const Face& face = s_Faces[f];
			for (GLuint c = 0; c < 4; ++c)
			{
				const glm::vec3 p = face.Normal + corners[c][0] * face.U + corners[c][1] * face.V;
				mesh.Vertices[f * 4 + c] = { 0.5f * p, face.Color };
			}

			const GLuint base = f * 4;
			const GLuint quad[6] = { base, base + 1, base + 2, base, base + 2, base + 3 };
			for (GLuint i = 0; i < 6; ++i)
				mesh.Indices[f * 6 + i] = quad[i];
		}
		return mesh;
	}

	const CubeMesh s_Cube = BuildCube();

}

AppLayer::AppLayer()
{
	std::println("OpenGL {} on {}", (const char*)glGetString(GL_VERSION), (const char*)glGetString(GL_RENDERER));

	// Create shaders
	m_Shader = Renderer::CreateGraphicsShader("Shaders/Cube.vert.glsl", "Shaders/Cube.frag.glsl");

	// Create geometry (vertex + index buffers and vertex array, using direct state access)
	glCreateVertexArrays(1, &m_VertexArray);
	glCreateBuffers(1, &m_VertexBuffer);
	glCreateBuffers(1, &m_IndexBuffer);

	glNamedBufferStorage(m_VertexBuffer, sizeof(s_Cube.Vertices), s_Cube.Vertices.data(), 0);
	glNamedBufferStorage(m_IndexBuffer, sizeof(s_Cube.Indices), s_Cube.Indices.data(), 0);

	// Bind the VBO to VAO at binding index 0, and the index buffer to the VAO
	glVertexArrayVertexBuffer(m_VertexArray, 0, m_VertexBuffer, 0, sizeof(Vertex));
	glVertexArrayElementBuffer(m_VertexArray, m_IndexBuffer);

	// Enable attributes
	glEnableVertexArrayAttrib(m_VertexArray, 0); // position
	glEnableVertexArrayAttrib(m_VertexArray, 1); // color

	// Format: location, size, type, normalized, relative offset
	glVertexArrayAttribFormat(m_VertexArray, 0, 3, GL_FLOAT, GL_FALSE, static_cast<GLuint>(offsetof(Vertex, Position)));
	glVertexArrayAttribFormat(m_VertexArray, 1, 3, GL_FLOAT, GL_FALSE, static_cast<GLuint>(offsetof(Vertex, Color)));

	// Link attribute locations to binding index 0
	glVertexArrayAttribBinding(m_VertexArray, 0, 0);
	glVertexArrayAttribBinding(m_VertexArray, 1, 0);
}

AppLayer::~AppLayer()
{
	glDeleteVertexArrays(1, &m_VertexArray);
	glDeleteBuffers(1, &m_VertexBuffer);
	glDeleteBuffers(1, &m_IndexBuffer);

	glDeleteProgram(m_Shader);
}

void AppLayer::OnEvent(Core::Event& event)
{
	Core::EventDispatcher dispatcher(event);
	dispatcher.Dispatch<Core::KeyPressedEvent>([this](Core::KeyPressedEvent& e) { return OnKeyPressed(e); });
}

void AppLayer::OnUpdate(float ts)
{
	m_Angle += ts * s_RadiansPerSecond;
}

void AppLayer::OnRender()
{
	glm::vec2 framebufferSize = Core::Application::Get().GetFramebufferSize();
	const float aspectRatio = framebufferSize.y > 0.0f ? framebufferSize.x / framebufferSize.y : 1.0f;

	// Spin around a tilted axis so three faces are visible at once
	const glm::mat4 model = glm::rotate(glm::mat4(1.0f), m_Angle, glm::normalize(glm::vec3(1.0f, 1.0f, 0.3f)));
	const glm::mat4 view = glm::lookAt(glm::vec3(0.0f, 0.0f, 3.0f), // camera position
	                                   glm::vec3(0.0f),              // looking at the origin
	                                   glm::vec3(0.0f, 1.0f, 0.0f)); // up direction
	const glm::mat4 projection = glm::perspective(glm::radians(45.0f), aspectRatio, 0.1f, 100.0f);
	const glm::mat4 transform = projection * view * model;

	glUseProgram(m_Shader);

	// Uniforms
	glUniformMatrix4fv(0, 1, GL_FALSE, glm::value_ptr(transform));

	glViewport(0, 0, static_cast<GLsizei>(framebufferSize.x), static_cast<GLsizei>(framebufferSize.y));

	glEnable(GL_DEPTH_TEST); // nearer faces hide farther ones
	glEnable(GL_CULL_FACE);  // skip faces pointing away from the camera

	// Render
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glBindVertexArray(m_VertexArray);
	glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(s_Cube.Indices.size()), GL_UNSIGNED_INT, nullptr);
}

bool AppLayer::OnKeyPressed(Core::KeyPressedEvent& event)
{
	if (event.GetKeyCode() == GLFW_KEY_ESCAPE)
	{
		Core::Application::Get().Stop();
		return true;
	}

	return false;
}
