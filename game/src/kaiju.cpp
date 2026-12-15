#include "kaiju.h"
#include "track.h"
#include "transform_utils.h"
#include <cmath>
#include <iostream>

namespace
{
	constexpr float k_height = 18.f;             // kaiju height in world units
	constexpr float k_start_distance = -19.f;    // sleeps just behind the start line
	constexpr float k_wake_distance = 10.f;      // wakes when the car is this far along
	constexpr float k_wake_time = 1.5f;          // seconds spent waking up (head start)
	constexpr float k_far_gap = 40.f;            // further away than this: sprint
	constexpr float k_near_gap = 25.f;           // closer than this: ease off slightly
	constexpr float k_sprint_speed = 16.f;
	constexpr float k_hunt_speed = 12.5f;
	constexpr float k_close_speed = 11.5f;
	constexpr float k_catch_range = 10.f;        // caught if the kaiju gets this close
	constexpr float k_stop_before_tunnel = 10.f; // too big: stops just before the entrance
	constexpr float k_ground_height = 0.5f;
	constexpr float k_yaw_offset = 0.f;          // turn the model if it faces the wrong way

	float chase_speed(float gap)
	{
		if (gap > k_far_gap) return k_sprint_speed;
		if (gap > k_near_gap) return k_hunt_speed;
		return k_close_speed;
	}
}

kaiju::kaiju(const track& road) : m_distance(k_start_distance)
{
	// placeholder model
	engine::ref<engine::model> model = engine::model::create("assets/models/animated/warrior/warrior_animation.fbx");
	m_scale = k_height / model->size().y;
	m_half_height = model->size().y * m_scale / 2.f;
	m_offset = model->offset();

	engine::game_object_properties props;
	props.meshes = model->meshes();
	props.textures = model->textures();
	props.mesh_materials = model->mesh_materials();
	props.scale = glm::vec3(m_scale);
	props.rotation_axis = glm::vec3(0.f, 1.f, 0.f);
	m_object = engine::game_object::create(props);
	m_object->set_offset(m_offset);
	place(road);
}

void kaiju::reset(const track& road)
{
	m_state = kaiju_state::asleep;
	m_distance = k_start_distance;
	m_timer = 0.f;
	m_caught = false;
	place(road);
}

void kaiju::on_update(float dt, const track& road, float car_distance)
{
	m_timer += dt;
	switch (m_state)
	{
	case kaiju_state::asleep: 
		if (car_distance > k_wake_distance)
		{
			m_state = kaiju_state::waking;
			m_timer = 0.f;
			std::cout << "Kaiju: WAKING\n";
		}
		break;

	case kaiju_state::waking: 
		if (m_timer >= k_wake_time)
		{
			m_state = kaiju_state::chasing;
			std::cout << "Kaiju: CHASING\n";
		}
		break;

	case kaiju_state::chasing: 
		m_distance += chase_speed(car_distance - m_distance) * dt;
		if (m_distance >= road.tunnel_start() - k_stop_before_tunnel)
		{
			m_distance = road.tunnel_start() - k_stop_before_tunnel;
			m_state = kaiju_state::blocked;
			std::cout << "Kaiju: BLOCKED at the tunnel\n";
		}
		else if (car_distance - m_distance < k_catch_range)
		{
			m_caught = true;
		}
		break;

	case kaiju_state::blocked: 
		break;
	}
	place(road);
}

void kaiju::place(const track& road)
{
	const road_point& first = road.samples().front();
	glm::vec3 pos = first.position + first.direction * m_distance;
	glm::vec3 dir = first.direction;
	if (m_distance >= 0.f)
	{
		const road_point p = road.point_at(m_distance);
		pos = p.position;
		dir = p.direction;
	}

	const float yaw = std::atan2(dir.x, dir.z) + k_yaw_offset;
	const glm::vec3 o = m_offset * m_scale;
	const glm::vec3 centre(pos.x, k_ground_height + m_half_height, pos.z);
	m_object->set_position(centre - transform_utils::rotate_offset_y(o, yaw) + o);
	m_object->set_rotation_amount(yaw);
}

engine::ref<kaiju> kaiju::create(const track& road)
{
	return std::make_shared<kaiju>(road);
}
