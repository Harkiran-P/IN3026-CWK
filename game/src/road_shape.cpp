#include "road_shape.h"
#include "engine/renderer/mesh.h"

// build a road mesh from the samples 
road_shape::road_shape(const std::vector<road_point>& samples, float half_width, float tile_length)
{	
	using vertex = engine::mesh::vertex;
	const glm::vec3 up(0.f, 1.f, 0.f);

	std::vector<vertex> vertices;
	std::vector<uint32_t> indices;
	
	for (const road_point& s : samples) {
		const float v = s.distance / tile_length;
		vertices.push_back(vertex(s.position - s.side * half_width, up, { 0.f, v }));
		vertices.push_back(vertex(s.position + s.side * half_width, up, { 1.f, v }));
	}
	for (uint32_t i = 0; i + 1 < (uint32_t)samples.size(); ++i) {
		const uint32_t l0 = 2*i, r0 = 2*i + 1, l1 = 2*i + 2, r1 = 2*i + 3;
		indices.insert(indices.end(), { l0, r0, l1});
		indices.insert(indices.end(), { r0, r1, l1 });
	}

	m_mesh = engine::mesh::create(vertices, indices);
}

engine::ref<road_shape> road_shape::create(const std::vector<road_point>& samples, float half_width, float tile_length)
{
	return std::make_shared<road_shape>(samples, half_width, tile_length);
}
