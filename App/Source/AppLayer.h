#pragma once

#include "Core/Layer.h"
#include "Core/InputEvents.h"

#include <stdint.h>

// Draws a spinning 3D cube in the center of the window.
class AppLayer : public Core::Layer
{
public:
	AppLayer();
	virtual ~AppLayer();

	virtual void OnEvent(Core::Event& event) override;

	virtual void OnUpdate(float ts) override;
	virtual void OnRender() override;
private:
	bool OnKeyPressed(Core::KeyPressedEvent& event);
private:
	uint32_t m_Shader = 0;
	uint32_t m_VertexArray = 0;
	uint32_t m_VertexBuffer = 0;
	uint32_t m_IndexBuffer = 0;

	float m_Angle = 0.0f;
};
