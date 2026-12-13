#pragma once
#include <engine.h>

// A mountain built from a cone made of stacked rings
class mountain
{
public:
	mountain(float radius, float height, int segments = 32, int rings = 8);
	engine::ref<engine::mesh> mesh() const { return m_mesh; }
	static engine::ref<mountain> create(float radius, float height, int segments = 32, int rings = 8);

private:
	engine::ref<engine::mesh> m_mesh;
};
