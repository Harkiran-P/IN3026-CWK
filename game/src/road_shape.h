#pragma once
#include <engine.h>

#include "track.h"

class road_shape {

public:
	road_shape(const std::vector<road_point>& samples, float half_width, float tile_length);
	static engine::ref<road_shape> create(const std::vector<road_point>& samples, float half_width, float tile_length);
	engine::ref<engine::mesh> mesh() const { return m_mesh; }

private:
	engine::ref<engine::mesh> m_mesh;
};
