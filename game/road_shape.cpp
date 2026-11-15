#include "road_shape.h"
#include "engine/renderer/mesh.h"

road_shape::road_shape()
{
	using vertex = engine::mesh::vertex;
	const float h = 2.5f;  // 1/2 the tile's side length
	const glm::vec3 up(0.f, 1.f, 0.f);

	const std::vector<vertex> vertices = {
		  vertex({ -h, 0.f,  h }, up,{ 1.f, 0.f }),
		  vertex({ h, 0.f,  h }, up,{ 1.f, 1.f }),
		  vertex({ h, 0.f, -h }, up,{ 0.f, 1.f }),
		  vertex({ -h, 0.f, -h }, up,{ 0.f, 0.f }),
	};
	const std::vector<uint32_t> indices = { 0, 1, 2, 0, 2, 3 };

	m_mesh = engine::mesh::create(vertices, indices);
}

engine::ref<road_shape> road_shape::create()
{
	return std::make_shared<road_shape>();
}
