#include "mountain.h"
#include "engine/renderer/mesh.h"
#include <cmath>

mountain::mountain(float radius, float height, int segments, int rings)
{
	using vertex = engine::mesh::vertex;
	std::vector<vertex> vertices;
	std::vector<uint32_t> indices;
	const float two_pi = glm::two_pi<float>();

	// rings from the base (k = 0) up to the peak (k = rings, radius 0)
	for (int k = 0; k <= rings; ++k)
	{
		const float t = (float)k / rings;
		const float r = radius * (1.f - t);
		const float y = height * t;
		for (int j = 0; j <= segments; ++j)
		{
			const float theta = two_pi * j / segments;
			const float c = std::cos(theta), s = std::sin(theta);
			const glm::vec3 normal = glm::normalize(glm::vec3(height * c, radius, height * s));
			const glm::vec2 uv(4.f * j / segments, 2.f * t);
			vertices.push_back(vertex({ r * c, y, r * s }, normal, uv));
		}
	}

	const int row = segments + 1;
	for (int k = 0; k < rings; ++k)
		for (int j = 0; j < segments; ++j)
		{
			const uint32_t a = k * row + j, b = a + 1, c = a + row, d = c + 1;
			indices.insert(indices.end(), { a, c, b });
			indices.insert(indices.end(), { b, c, d });
		}

	m_mesh = engine::mesh::create(vertices, indices);
}

engine::ref<mountain> mountain::create(float radius, float height, int segments, int rings)
{
	return std::make_shared<mountain>(radius, height, segments, rings);
}
