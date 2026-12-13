#pragma once
#include <engine.h>
#include "track.h" // for road_point

class tunnel
{
public:
	tunnel(const std::vector<road_point>& samples, float inner_radius, float thickness,
		float tile_length, int segments = 24);
	engine::ref<engine::mesh> mesh() const { return m_mesh; }
	static engine::ref<tunnel> create(const std::vector<road_point>& samples, float inner_radius,
		float thickness, float tile_length, int segments = 24);

private:
	engine::ref<engine::mesh> m_mesh;
};
