#pragma once
#include <engine.h>
#include <vector>
#include <limits>

struct road_point {
	glm::vec3 position;
	glm::vec3 direction;
	glm::vec3 side;
	float distance = 0.f;
};

class track
{
public:
	track();

	void render(const engine::ref<engine::shader>& shader) const;
	road_point sample(float s) const;
	float half_width() const;
	float dist_from_centre(const glm::vec3& pos) const;
	const std::vector<road_point> samples() const { return m_samples; }
	float length() const { return m_samples.empty() ? 0.f : m_samples.back().distance;}
	const std::vector<engine::ref<engine::game_object>>& tiles() const { return m_tiles; }
	static engine::ref<track> create();

private:
	void build_centre_line();
	void build_tiles();
	void build_samples();
	std::vector<road_point> m_samples;
	std::vector<glm::vec3> m_points;
	bool m_is_loop = true;
	std::vector<engine::ref<engine::game_object>> m_tiles;
};
