#include "village.h"
#include "track.h"
#include <cmath>
#include <iostream>

namespace
{
	const std::string k_folder = "assets/models/village/";

	constexpr unsigned int k_seed = 21;
	constexpr float k_ground_height = 0.5f;
	constexpr float k_terrain_limit = 198.f;

	constexpr float k_gate_distance = 12.f; // how far into the village the gate stands
	constexpr float k_gate_scale = 6.5f;    // big enough for its posts to stand either side of the road

	constexpr float k_first_house = 32.f;   // leaves room for the gate
	constexpr float k_last_house = 14.f;    // stops this far before the tunnel
	constexpr float k_house_spacing = 19.f; // distance along the road from one house to the next
	constexpr float k_house_setback = 11.f; // road edge to the middle of a house
	constexpr float k_house_radius = 7.f;   // space a house needs around it
	constexpr float k_house_footprint = 6.5f; // area kept clear once a house is placed
	constexpr float k_min_house_scale = 1.6f;
	constexpr float k_max_house_scale = 2.f;

	constexpr float k_lamp_forward = 3.6f;
	constexpr float k_lamp_height = 2.1f;
	constexpr float k_fence_setback = 1.5f;
	constexpr float k_fence_scale = 1.4f;
	constexpr float k_tree_setback = 9.f;
	constexpr float k_prop_setback = 4.f;
	constexpr float k_prop_scale = 1.5f;
}

village::village(const track& road, const std::vector<avoid_circle>& avoid)
	: m_avoid(avoid), m_rng(k_seed)
{
	// Village models by YumeForge, credited in README.md
	m_gate = engine::model::create(k_folder + "ToriGate.fbx");
	m_house = engine::model::create(k_folder + "House_4x5.fbx");
	m_tree = engine::model::create(k_folder + "Tree_RedPlum.fbx");
	m_fence = engine::model::create(k_folder + "Fence_Wood.fbx");
	for (const char* file : { "Barrel.fbx", "WoodenBox_Stack.fbx", "Log_Cluster.fbx", "LogStorage.fbx" })
		m_props.push_back(engine::model::create(k_folder + file));

	build_gate(road);
	build_side(road, -1.f);
	build_side(road, 1.f);
	std::cout << "Village objects placed: " << m_objects.size() << "\n";
}

void village::build_gate(const track& road)
{
	const road_point p = road.point_at(road.city_start() + k_gate_distance);
	place(m_gate, p.position, -p.direction, k_gate_scale);
}

// Walks along one side of the road placing a house, then filling the gap after it
void village::build_side(const track& road, float side)
{
	const float end = road.tunnel_start() - k_last_house;
	// start one side half a step later so the houses are staggered across the road
	const float start = road.city_start() + k_first_house + (side > 0.f ? k_house_spacing / 2.f : 0.f);

	for (float distance = start; distance < end; distance += k_house_spacing)
	{
		const road_point p = road.point_at(distance);
		const glm::vec3 away = p.side * side;
		const glm::vec3 centre = p.position + away * (road.half_width() + k_house_setback);

		if (is_free(road, centre, k_house_radius))
		{
			const float scale = random(k_min_house_scale, k_max_house_scale);
			place(m_house, centre, -away, scale);
			m_lamps.push_back(centre - away * (k_lamp_forward * scale) + glm::vec3(0.f, k_lamp_height * scale, 0.f));
		}

		if (distance + k_house_spacing / 2.f < end)
			build_gap(road, distance + k_house_spacing / 2.f, side);
	}
}

// A fence along the road with a prop and a plum tree behind it
void village::build_gap(const track& road, float distance, float side)
{
	const road_point p = road.point_at(distance);
	const glm::vec3 away = p.side * side;
	const glm::vec3 edge = p.position + away * road.half_width();

	const glm::vec3 fence = edge + away * k_fence_setback;
	if (is_free(road, fence, 1.f))
		place(m_fence, fence, -away, k_fence_scale);

	const glm::vec3 prop = edge + away * k_prop_setback + p.direction * random(-2.f, 2.f);
	std::uniform_int_distribution<size_t> pick(0, m_props.size() - 1);
	const engine::ref<engine::model>& prop_model = m_props[pick(m_rng)];
	if (is_free(road, prop, 2.f))
		place(prop_model, prop, -away, k_prop_scale);

	const glm::vec3 tree = edge + away * k_tree_setback;
	if (is_free(road, tree, 3.f))
		place(m_tree, tree, glm::vec3(random(-1.f, 1.f), 0.f, 1.f), random(1.3f, 1.9f));
}

bool village::is_free(const track& road, const glm::vec3& centre, float radius) const
{
	if (road.dist_from_centre(centre) < road.half_width() + radius)
		return false;
	if (std::abs(centre.x) + radius > k_terrain_limit || std::abs(centre.z) + radius > k_terrain_limit)
		return false;

	for (const avoid_circle& c : m_avoid)
		if (glm::length(glm::vec2(centre.x - c.centre.x, centre.z - c.centre.z)) < c.radius + radius)
			return false;
	return true;
}

void village::place(const engine::ref<engine::model>& model, const glm::vec3& position, const glm::vec3& face, float scale)
{
	engine::game_object_properties props;
	props.meshes = model->meshes();
	props.textures = model->textures();
	props.mesh_materials = model->mesh_materials();
	// these models have their origin at ground level, so no centring offset is needed
	props.position = glm::vec3(position.x, k_ground_height, position.z);
	props.scale = glm::vec3(scale);
	props.rotation_axis = glm::vec3(0.f, 1.f, 0.f);
	props.rotation_amount = std::atan2(face.x, face.z); // the models' fronts point along +z
	props.is_static = true;
	m_objects.push_back(engine::game_object::create(props));
}

float village::random(float min, float max)
{
	return std::uniform_real_distribution<float>(min, max)(m_rng);
}

void village::render(const engine::ref<engine::shader>& shader) const
{
	for (const auto& object : m_objects)
		engine::renderer::submit(shader, object);
}

engine::ref<village> village::create(const track& road, const std::vector<avoid_circle>& avoid)
{
	return std::make_shared<village>(road, avoid);
}
