#include "track.h"
#include "road_shape.h"

namespace
{
	constexpr float k_road_centre = 30.f; 
	constexpr float k_road_half_width = 5.f;
	constexpr float k_road_height = 0.55f;
	constexpr float k_tile_scale = 2.f;
	constexpr float k_tile_length = 10.f;
}

track::track()
{
	build_centre_line();
	build_tiles();
}

void track::build_centre_line()
{
	const float c = k_road_centre;
	m_points = {
		{ -c, 0.f, -c },
		{ c, 0.f, -c },
		{ c, 0.f,  c },
		{ -c, 0.f,  c }
	};
	m_is_loop = true;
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
