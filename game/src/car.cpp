#include "car.h"
#include "transform_utils.h"
#include "track.h"
#include <limits>
#include <cmath>

namespace
{
	// Car handling values
	constexpr float k_max_speed = 12.f;  // top speed
	constexpr float k_max_reverse = 5.f;   // top reverse speed
	constexpr float k_acceleration = 8.f;   //  while holding up (or down when reversing)
	constexpr float k_brake = 14.f;  // while holding down but still moving forward
	constexpr float k_friction = 4.f;   // slow-down
	constexpr float k_turn_rate = 0.8f; // radians per second at top speed
	constexpr float k_steer_response = 4.f;
	constexpr float k_world_limit = 195.f;  // keep the car on the terrain

	constexpr float k_car_size = 3.f;
	constexpr float k_ground_height = 0.5f;
	constexpr float k_start_x = -180.f;
	constexpr float k_start_z = 180.f;
	constexpr float k_start_heading = -1.5707963f;

	constexpr float k_edge_road = 1.f;
	constexpr float k_edge_release = 0.2f;    // distance from the edge before another hit counts
	constexpr float k_hit_speed_kept = 0.7f;  // fraction of speed left after hitting the edge
	constexpr float k_bounce = 0.5f;          // bounciness (0 = none, 1 = full rebound)
	constexpr float k_min_bounce = 1.f;       // so gentle scrapes still push the car away
	constexpr float k_bounce_damping = 4.f;   // how quickly the bounce dies away
}

car::car()
{
	// load and scale
	engine::ref<engine::model> car_model = engine::model::create("assets/models/Tofu Car [fbx]/Tofu Car.fbx");
	const float scale = k_car_size / glm::max(car_model->size().x, glm::max(car_model->size().y, car_model->size().z));
	engine::game_object_properties props;
	props.meshes = car_model->meshes();
	props.textures = car_model->textures();
	props.mesh_materials = car_model->mesh_materials();
	props.position = {k_start_x, k_ground_height + car_model->size().y * scale/2.f, k_start_z};
	props.scale = glm::vec3(scale);
	props.bounding_shape = car_model->size() / 2.f * scale;

	m_object = engine::game_object::create(props);
	m_object->set_offset(car_model->offset());
	m_start_position = m_object->position();
	reset();
}

// Put the car back on the start line, stationary and facing down the road
void car::reset()
{
	m_position = m_start_position;
	m_heading = k_start_heading;
	m_speed = 0.f;
	m_steer = 0.f;
	m_knockback = glm::vec3(0.f);
	m_touching_edge = false;
	apply_transform();
}

void car::on_update(const engine::timestep& ts)
{
	const float dt = ts.seconds();
	const bool up = engine::input::key_pressed(engine::key_codes::KEY_UP);
	const bool down = engine::input::key_pressed(engine::key_codes::KEY_DOWN);
	const bool left = engine::input::key_pressed(engine::key_codes::KEY_LEFT);
	const bool right = engine::input::key_pressed(engine::key_codes::KEY_RIGHT);

	update_speed(dt, up, down);
	update_heading(dt, left, right);

	m_position += (forward() * m_speed + m_knockback) * dt;
	m_knockback *= std::exp(-k_bounce_damping * dt);
	m_position.x = glm::clamp(m_position.x, -k_world_limit, k_world_limit);
	m_position.z = glm::clamp(m_position.z, -k_world_limit, k_world_limit);

	apply_transform();
}

void car::keep_on_road(const track& road) {
	const auto& samples = road.samples();
	if (samples.empty()) return;

	size_t best = 0;
	float best_d2 = std::numeric_limits<float>::max();
	for (size_t i = 0; i < samples.size(); ++i) {
		const glm::vec2 d(m_position.x - samples[i].position.x, m_position.z - samples[i].position.z);
		const float d2 = glm::dot(d, d);
		if (d2 < best_d2) { best_d2 = d2; best = i; }
	}
	const road_point& s = samples[best];

	glm::vec3 offset = m_position - s.position;
	offset.y = 0.f;
	const float sideways = glm::dot(offset, s.side);
	const float limit = road.half_width() - k_edge_road;

	if (std::abs(sideways) <= limit) {
		if (std::abs(sideways) < limit - k_edge_release)
			m_touching_edge = false;
		return;
	}

	// push the car back to the edge of the road
	const glm::vec3 outward = s.side * glm::sign(sideways);
	m_position -= outward * (std::abs(sideways) - limit);

	// how fast the car is driving into the edge
	const float impact = glm::dot(forward() * m_speed, outward);
	if (impact > 0.f && !m_touching_edge) {
		m_speed *= k_hit_speed_kept;
		m_knockback = -outward * ((1.f + k_bounce) * impact + k_min_bounce);
		m_touching_edge = true;
	}
	apply_transform();
}

void car::update_speed(float dt, bool up, bool down)
{
	if (up)
		m_speed += k_acceleration * dt;
	else if (down)
		m_speed -= (m_speed > 0.f ? k_brake : k_acceleration) * dt;
	else
	{
		const float drag = k_friction * dt;
		if (m_speed > drag)
			m_speed -= drag;
		else if (m_speed < -drag)
			m_speed += drag;
		else
			m_speed = 0.f;
	}
	m_speed = glm::clamp(m_speed, -k_max_reverse, k_max_speed);
}

void car::update_heading(float dt, bool left, bool right)
{
	float target = 0.f;
	if (left) target += 1.f;
	if (right) target -= 1.f;
	m_steer += (target - m_steer) * glm::min(1.f, k_steer_response * dt);
	m_heading += m_steer * k_turn_rate * (m_speed / k_max_speed) * dt;
}

void car::apply_transform()
{
	const glm::vec3 o = m_object->offset() * m_object->scale();
	const glm::vec3 rotated_offset = transform_utils::rotate_offset_y(o, m_heading);
	m_object->set_rotation_amount(m_heading);
	m_object->set_position(m_position - rotated_offset + o);
}

glm::vec3 car::forward() const
{
	return transform_utils::heading_to_forward(m_heading);
}

engine::ref<car> car::create()
{
	return std::make_shared<car>();
}
