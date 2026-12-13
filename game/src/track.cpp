#ifndef GLM_ENABLE_EXPERIMENTAL
#define GLM_ENABLE_EXPERIMENTAL
#endif

#include "track.h"
#include "road_shape.h"
#include "tunnel.h"
#include <iostream>
#include <algorithm>

#include <cmath>
#include <glm/gtx/spline.hpp>

namespace
{
	constexpr float k_road_half_width = 5.f;
	constexpr float k_road_height = 0.55f;
	constexpr float k_tile_length = 10.f;
	constexpr float k_sample_spacing = 1.f;
	constexpr int k_city_start_point = 15;
	constexpr int k_tunnel_start_point = 21;
	constexpr float k_tunnel_radius = 6.5f;  
	constexpr float k_tunnel_thickness = 1.f;  
}

track::track()
{
	build_centre_line();
	build_samples();
	build_zone();
	build_road();
	build_tunnel();
}

void track::build_centre_line()
{
	m_points = {
		// city points
		{ -180.f, 0.f, 180.f },
		{ -180.f, 0.f, 145.f },
		{ -150.f, 0.f, 115.f },
		{ -170.f, 0.f, 80.f },
		{ -140.f, 0.f, 50.f },
		{-100.f, 0.f, 70.f},
		{-80.f, 0.f, 120.f},
		{ -40.f, 0.f, 140.f },
		{ -10.f, 0.f, 100.f },
		{ -30.f, 0.f, 60.f },
		{ 0.f, 0.f, 30.f },
		{ 40.f, 0.f, 50.f },
		{ 60.f, 0.f, 100.f },
		{ 100.f, 0.f, 120.f },
		{ 140.f, 0.f, 95.f },
		{ 150.f, 0.f, 50.f }, 
		// mountain points
		{ 150.f, 0.f, 10.f },
		{ 150.f, 0.f, -50.f },
		{ 150.f, 0.f, -115.f },
		{ 135.f, 0.f, -138.f },
		{ 60.f, 0.f, -140.f },
		{ -40.f, 0.f, -140.f },
		// tunnel points
		{ -100.f, 0.f, -140.f },
		{ -150.f, 0.f, -140.f }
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

// finds the sampled track point nearest to a 3D position on the XZ plane
size_t track::nearest_sample(const glm::vec3& pos) const {
	size_t best = 0;
	float best_d2 = std::numeric_limits<float>::max();
	for (size_t i = 0; i < m_samples.size(); ++i) {
		const glm::vec2 d(pos.x - m_samples[i].position.x, pos.z - m_samples[i].position.z);
		const float d2 = glm::dot(d, d);
		if (d2 < best_d2) { best_d2 = d2; best = i; }
	}
	return best;
}

float track::distance_along(const glm::vec3& pos) const {
	return m_samples.empty() ? 0.f : m_samples[nearest_sample(pos)].distance;
}

road_point track::point_at(float distance) const
{
	auto it = std::lower_bound(m_samples.begin(), m_samples.end(), distance,
		[](const road_point& p, float d) { return p.distance < d; });
	return it == m_samples.end() ? m_samples.back() : *it;
}

void track::build_zone() {
	m_city_start = distance_along(m_points[k_city_start_point]);
	m_tunnel_start = distance_along(m_points[k_tunnel_start_point]);
	std::cout << "CITY starts at" << m_city_start << ", TUNNEL starts at " << m_tunnel_start << "\n";
}

zone track::get_zone(float distance) const{
	if (distance >= m_tunnel_start) return zone::tunnel;
	if (distance >= m_city_start) return zone::city;
	return zone::forest;
}

// build a road mesh from the samples
void track::build_road() {
	engine::ref<road_shape> road = road_shape::create(m_samples, k_road_half_width, k_tile_length);
	engine::game_object_properties props;
	props.meshes = { road->mesh() };

	props.textures = {engine::texture_2d::create("assets/textures/road.png", true)};
	props.position = glm::vec3(0.f, k_road_height, 0.f);
	props.is_static = true;
	m_road = engine::game_object::create(props);
}

// Builds the tunnel arch over every road sample in the TUNNEL zone
void track::build_tunnel()
{
	std::vector<road_point> tunnel_samples;
	for (const road_point& s : m_samples)
		if (s.distance >= m_tunnel_start)
			tunnel_samples.push_back(s);
	if (tunnel_samples.size() < 2) return;

	auto shape = tunnel::create(tunnel_samples, k_tunnel_radius, k_tunnel_thickness, k_tile_length);
	engine::game_object_properties props;
	props.meshes = { shape->mesh() };
	props.textures = { engine::texture_2d::create("assets/textures/mountain.jpg", false) }; 
	props.position = glm::vec3(0.f, k_road_height, 0.f);
	props.is_static = true;
	m_tunnel = engine::game_object::create(props);
}

// sample a point on the track where 0 is the start and 1 is the end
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

// calculate the distance from a point to the centre line of the track
float track::dist_from_centre(const glm::vec3& pos) const
{
	// Distance (ignoring height) from a position to the nearest point on the road's centre line
	if (m_samples.empty()) return 0.f;
	const glm::vec3& p = m_samples[nearest_sample(pos)].position;
	return glm::length(glm::vec2(pos.x - p.x, pos.z - p.z));
}

void track::render(const engine::ref<engine::shader>& shader) const
{
	engine::renderer::submit(shader, m_road);
	if (m_tunnel) engine::renderer::submit(shader, m_tunnel);
}

engine::ref<track> track::create()
{
	return std::make_shared<track>();
}
