#ifndef GLM_ENABLE_EXPERIMENTAL
#define GLM_ENABLE_EXPERIMENTAL
#endif

#include "track.h"
#include "road_shape.h"
#include <iostream>

#include <cmath>
#include <glm/gtx/spline.hpp>

namespace
{
	constexpr float k_road_centre = 30.f; 
	constexpr float k_road_half_width = 5.f;
	constexpr float k_road_height = 0.55f;
	constexpr float k_tile_scale = 2.f;
	constexpr float k_tile_length = 10.f;
	constexpr float k_sample_spacing = 1.f;
}

track::track()
{
	build_centre_line();
	build_samples();
	build_tiles();
}

void track::build_centre_line()
{
	m_points = {
		// city points
		{ -80.f, 0.f, 80.f },
		{ -80.f, 0.f, 40.f },
		{ -80.f, 0.f, 10.f },
		{ -70.f, 0.f, 0.f },
		{ -30.f, 0.f, 0.f },
		{-5.f, 0.f, 0.f},
		{0.f, 0.f, -10.f},
		// mountain points
		{ 5.f, 0.f, -30.f },
		{ 20.f, 0.f, -40.f },
		{ 25.f, 0.f, -55.f },
		{ 45.f, 0.f, -60.f },
		{ 55.f, 0.f, -75.f },
		// tunnel points
		{ 70.f, 0.f, -80.f },
		{ 90.f, 0.f, -80.f }
	};
	m_is_loop = false;
}

void track::build_samples() {

	m_samples.clear();
	const int num_points = (int)m_points.size();

	// clamp the index so the first and last points are sampled
	auto point = [&](int i) {
		return m_points[glm::clamp(i, 0, num_points - 1)];
		};

	// sample the track using Catmull-Rom splines
	for (int i = 0; i < num_points; ++i) {
		const glm::vec3 p0 = point(i - 1), p1 = point(i), p2 = point(i + 1), p3 = point(i + 2);
		const int steps = glm::max(1, (int)std::ceil(glm::length(p2 - p1) / k_sample_spacing));
		for (int k = 0; k < steps; ++k) {
			road_point rp;
			rp.position = glm::catmullRom(p0, p1, p2, p3, (float)k / steps);
			m_samples.push_back(rp);
		}
	}
	road_point last;
	last.position = m_points.back();
	m_samples.push_back(last);

	// calculate distance, direction and side for each sample
	const glm::vec3 up(0.f, 1.f, 0.f);
	float dist = 0.f;
	for (size_t i = 0; i < m_samples.size(); ++i) {
		if (i > 0)
			dist += glm::length(m_samples[i].position - m_samples[i - 1].position);
		m_samples[i].distance = dist;

		const size_t a = (i + 1 < m_samples.size()) ? i : i-1;
		m_samples[i].direction = glm::normalize(m_samples[a+1].position - m_samples[a].position);
		m_samples[i].side = glm::normalize(glm::cross(m_samples[i].direction, up));
	}

	// debug print
	float max_gap = 0.f;
	for (size_t i = 1; i < m_samples.size(); ++i)
		max_gap = glm::max(max_gap, glm::length(m_samples[i].position - m_samples[i - 1].position));
	std::cout << "Track samples: " << m_samples.size() << ", max gap: " << max_gap << std::endl;

	for (size_t i = 0; i < m_samples.size(); i+=20) {	
		std::cout << "S" << i << "pos(" << m_samples[i].position.x << "," << m_samples[i].position.z << ") dir(" << m_samples[i].direction.x << "," << m_samples[i].direction.z << ") d=" << m_samples[i].distance << std::endl;
	}

}

void track::build_tiles() {
	engine::ref<road_shape> road = road_shape::create();
	engine::ref<engine::texture_2d> texture = engine::texture_2d::create("assets/textures/road.png", true);

	auto add_tile = [&](const glm::vec3& position, float yaw) {
		engine::game_object_properties props;
		props.meshes = { road->mesh() };
		props.textures = { texture };
		props.position = position;
		props.scale = glm::vec3(k_tile_scale);
		props.rotation_axis = glm::vec3(0.f, 1.f, 0.f);
		props.rotation_amount = yaw;
		props.is_static = true;
		m_tiles.push_back(engine::game_object::create(props));
	};

	const int half_row = (int)(k_road_centre / k_tile_length);

	for (int i = -half_row; i <= half_row; ++i) {
		add_tile(glm::vec3(i * k_tile_length, k_road_height, -k_road_centre), 0.f);
		add_tile(glm::vec3(i * k_tile_length, k_road_height, k_road_centre), 0.f);
	}
	for (int i = -half_row + 1; i <= half_row - 1; ++i) {
		add_tile(glm::vec3(k_road_centre, k_road_height, i * k_tile_length), glm::radians(90.f));
		add_tile(glm::vec3(-k_road_centre, k_road_height, i * k_tile_length), glm::radians(90.f));
	}
}

road_point track::sample(float s) const
{
	const int num_points = (int)m_points.size();
	const int segment = m_is_loop ? num_points : num_points - 1;

	s = glm::clamp(s, 0.f, 1.f);
	const float f = s * segment;
	const int segmentx = glm::min((int)f, segment - 1);
	const float local = f - segmentx;

	const glm::vec3& a = m_points[segmentx];
	const glm::vec3& b = m_points[(segmentx + 1) % num_points];

	road_point p;
	p.position = glm::mix(a, b, local);
	p.direction = glm::normalize(b - a);
	p.side = glm::normalize(glm::cross(p.direction, glm::vec3(0.f, 1.f, 0.f)));
	return p;
}

float track::half_width() const
{
	return k_road_half_width;
}

float track::dist_from_centre(const glm::vec3& pos) const
{
	const int point_count = (int)m_points.size();
	const int segment_count = m_is_loop ? point_count : point_count - 1;
	const glm::vec2 p(pos.x, pos.z);

	float closest = std::numeric_limits<float>::max();
	for (int i = 0; i < segment_count; ++i) {
		const glm::vec3& a3 = m_points[i];
		const glm::vec3& b3 = m_points[(i + 1) % point_count];
		const glm::vec2 a(a3.x, a3.z), b(b3.x, b3.z);

		const glm::vec2 ab = b - a;
		const float t = glm::clamp(glm::dot(p - a, ab) / glm::dot(ab, ab), 0.f, 1.f);
		closest = glm::min(closest, glm::length(p - (a + t * ab)));
	}
	return closest;
}

void track::render(const engine::ref<engine::shader>& shader) const
{
	for (const auto& tile : m_tiles)
	{
		engine::renderer::submit(shader, tile);
	}
}

engine::ref<track> track::create()
{
	return std::make_shared<track>();
}
