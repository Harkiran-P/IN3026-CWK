#pragma once
#include <engine.h>

class road_shape {

public:
	road_shape();
	engine::ref<engine::mesh> mesh() const { return m_mesh; }
	static engine::ref<road_shape> create();

private:
	engine::ref<engine::mesh> m_mesh;
};
