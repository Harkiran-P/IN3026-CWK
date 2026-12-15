#pragma once
#include <engine.h>
#include <vector>
#include <limits>

enum class zone { forest, city, tunnel};

inline const char* zone_name(zone z) {
	switch (z)
	{
	case zone::forest: return "FORtEST";
	case zone::city: return "CITY";
	default: return "TUNNEL";
	}
}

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
	const std::vector<road_point>& samples() const { return m_samples; }
	float length() const { return m_samples.empty() ? 0.f : m_samples.back().distance;}
	zone get_zone(float distance) const;
	float distance_along(const glm::vec3& pos) const;
	road_point point_at(float distance) const;
	float tunnel_start() const { return m_tunnel_start; }
	float city_start() const { return m_city_start; }
	static engine::ref<track> create();

private:
	void build_centre_line();
	void build_samples();
	void build_road();

	void build_tunnel();
	engine::ref<engine::game_object> m_tunnel;

	engine::ref<engine::game_object> m_road;
	std::vector<road_point> m_samples;

	void build_zone();
	size_t nearest_sample(const glm::vec3& pos) const;
	float m_city_start = 0.f;
	float m_tunnel_start = 0.f;

	std::vector<glm::vec3> m_points;
	bool m_is_loop = true;
};
