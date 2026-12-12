#include "car.h"
#include "transform_utils.h"

namespace
{
	// Car handling values
	constexpr float k_max_speed = 12.f;  // top speed
	constexpr float k_max_reverse = 5.f;   // top reverse speed
	constexpr float k_acceleration = 8.f;   //  while holding up (or down when reversing)
	constexpr float k_brake = 14.f;  // while holding down but still moving forward
	constexpr float k_friction = 4.f;   // slow-down
	constexpr float k_turn_rate = 1.8f;  // radians per second at top speed
	constexpr float k_world_limit = 195.f;  // keep the car on the terrain

	constexpr float k_car_size = 3.f;
	constexpr float k_ground_height = 0.5f;
	constexpr float k_start_x = -180.f;
	constexpr float k_start_z = 180.f;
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
	m_position = m_object->position();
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

	m_position += forward() * m_speed * dt;
	m_position.x = glm::clamp(m_position.x, -k_world_limit, k_world_limit);
	m_position.z = glm::clamp(m_position.z, -k_world_limit, k_world_limit);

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
	float steer = 0.f;
	if (left)  steer += 1.f;
	if (right) steer -= 1.f;
	m_heading += steer * k_turn_rate * (m_speed / k_max_speed) * dt;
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
