#include "kaiju.h"
#include "track.h"
#include <cmath>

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
	constexpr float k_model_height = 14.34f;     // feet to top of head
	constexpr float k_model_feet_y = -0.09f;     // lowest point relative to the model origin
	constexpr float k_model_nose_z = 14.43f;     // nose, ahead of the origin (model faces +z)

	// Animation clip indices in Trex.fbx
	constexpr uint32_t k_clip_attack = 0;
	constexpr uint32_t k_clip_idle = 2;
	constexpr uint32_t k_clip_run = 4;

	float chase_speed(float gap)
	{
		if (gap > k_far_gap) return k_sprint_speed;
		if (gap > k_near_gap) return k_hunt_speed;
		return k_close_speed;
	}
}

kaiju::kaiju(const track& road) : m_distance(k_start_distance)
{
	// Rigged T-Rex
	m_mesh = engine::skinned_mesh::create("assets/models/kaiju/Trex.fbx");
	m_mesh->switch_root_movement(false);  
	m_scale = k_height / k_model_height;

	engine::game_object_properties props;
	props.animated_mesh = m_mesh;
	// A non-empty texture list makes the shader sample textures
	props.textures = m_mesh->textures();
	props.scale = glm::vec3(m_scale);
	props.rotation_axis = glm::vec3(0.f, 1.f, 0.f);
	m_object = engine::game_object::create(props);

	play(k_clip_idle);
	m_mesh->on_update(engine::timestep(0.f));   
	place(road);
}

void kaiju::reset(const track& road)
{
	m_state = kaiju_state::asleep;
	m_distance = k_start_distance;
	m_timer = 0.f;
	m_caught = false;
	play(k_clip_idle);
	m_mesh->on_update(engine::timestep(0.f));   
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
			play(k_clip_attack);   // roars while waking up
		}
		break;

	case kaiju_state::waking:
		if (m_timer >= k_wake_time)
		{
			m_state = kaiju_state::chasing;
			play(k_clip_run);
		}
		break;

	case kaiju_state::chasing:
		m_distance += chase_speed(car_distance - m_distance) * dt;
		if (m_distance >= road.tunnel_start() - k_stop_before_tunnel)
		{
			m_distance = road.tunnel_start() - k_stop_before_tunnel;
			m_state = kaiju_state::blocked;
			play(k_clip_attack);   // furious at the tunnel entrance
		}
		else if (car_distance - m_distance < k_catch_range)
		{
			m_caught = true;
		}
		break;

	case kaiju_state::blocked:
		break;
	}

	m_mesh->on_update(engine::timestep(dt));   // advance the animation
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

	// m_distance is nose
	const float yaw = std::atan2(dir.x, dir.z) + k_yaw_offset;
	const glm::vec3 facing(std::sin(yaw), 0.f, std::cos(yaw));
	const float feet_y = k_ground_height - k_model_feet_y * m_scale;
	const glm::vec3 nose_to_origin = -facing * (k_model_nose_z * m_scale);

	m_object->set_position(glm::vec3(pos.x, feet_y, pos.z) + nose_to_origin);
	m_object->set_rotation_amount(yaw);
}

// Switches clip only when it changes
void kaiju::play(uint32_t clip)
{
	if (clip == m_clip)
		return;
	m_mesh->switch_animation(clip);
	m_clip = clip;
}

engine::ref<kaiju> kaiju::create(const track& road)
{
	return std::make_shared<kaiju>(road);
}
