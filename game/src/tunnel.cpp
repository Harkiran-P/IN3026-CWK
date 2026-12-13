#include "tunnel.h"
#include "engine/renderer/mesh.h"
#include <cmath>

tunnel::tunnel(const std::vector<road_point>& samples, float inner_radius, float thickness,
	float tile_length, int segments)
{
	using vertex = engine::mesh::vertex;
	std::vector<vertex> vertices;
	std::vector<uint32_t> indices;
	const glm::vec3 up(0.f, 1.f, 0.f);
	const float pi = glm::pi<float>();
	const uint32_t row = segments + 1;
	const uint32_t rings = (uint32_t)samples.size();

	auto add_shell = [&](float radius, bool inward)
		{
			const uint32_t base = (uint32_t)vertices.size();
			for (const road_point& s : samples)
				for (int j = 0; j <= segments; ++j)
				{
					const float theta = pi * j / segments;
					const glm::vec3 out = s.side * std::cos(theta) + up * std::sin(theta);
					const glm::vec3 normal = inward ? -out : out;
					const glm::vec2 uv(3.f * j / segments, s.distance / tile_length);
					vertices.push_back(vertex(s.position + out * radius, normal, uv));
				}

			for (uint32_t i = 0; i + 1 < rings; ++i)
				for (uint32_t j = 0; j < (uint32_t)segments; ++j)
				{
					const uint32_t a = base + i * row + j, b = a + 1, c = a + row, d = c + 1;
					if (inward) indices.insert(indices.end(), { a, b, c, c, b, d });
					else        indices.insert(indices.end(), { a, c, b, b, c, d }); 
				}
		};
	add_shell(inner_radius, true);
	add_shell(inner_radius + thickness, false);

	const road_point& s0 = samples.front();
	const uint32_t base = (uint32_t)vertices.size();
	for (int j = 0; j <= segments; ++j)
	{
		const float theta = pi * j / segments;
		const glm::vec3 out = s0.side * std::cos(theta) + up * std::sin(theta);
		const float u = 3.f * j / segments;
		vertices.push_back(vertex(s0.position + out * inner_radius, -s0.direction, { u, 0.f }));                 
		vertices.push_back(vertex(s0.position + out * (inner_radius + thickness), -s0.direction, { u, 0.1f })); 
	}
	for (uint32_t j = 0; j < (uint32_t)segments; ++j)
	{
		const uint32_t i0 = base + 2 * j, o0 = i0 + 1, i1 = i0 + 2, o1 = i0 + 3;
		indices.insert(indices.end(), { i0, o0, i1, o0, o1, i1 });
	}

	m_mesh = engine::mesh::create(vertices, indices);
}

engine::ref<tunnel> tunnel::create(const std::vector<road_point>& samples, float inner_radius,
	float thickness, float tile_length, int segments)
{
	return std::make_shared<tunnel>(samples, inner_radius, thickness, tile_length, segments);
}
