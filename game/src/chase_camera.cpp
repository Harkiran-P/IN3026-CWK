#include "chase_camera.h"
#include "car.h"
#include <cmath>

namespace
{
	constexpr float k_camera_distance = 6.f;
	constexpr float k_camera_height = 1.5f;
	constexpr float k_look = 1.f;
	constexpr float k_camera_smooth = 5.f;
}

void chase_camera::reset(engine::perspective_camera& camera, const car& target)
{
	m_position = ideal_pos(target);
	look_at_car(camera, target);
}

void chase_camera::on_update(engine::perspective_camera& camera, const car& target, const engine::timestep& time_step)
{
	const float blend = 1.f - std::exp(-k_camera_smooth * time_step.seconds());
	m_position += (ideal_pos(target) - m_position) * blend;
	look_at_car(camera, target);
}

glm::vec3 chase_camera::ideal_pos(const car& target) const
{
	return target.position() - target.forward() * k_camera_distance + glm::vec3(0.f, k_camera_height, 0.f);
}

void chase_camera::look_at_car(engine::perspective_camera& camera, const car& target) const
{
	camera.set_view_matrix(m_position, target.position() + target.forward() * k_look);
}
