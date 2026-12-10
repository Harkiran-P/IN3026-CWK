#pragma once
#include <engine.h>

class car;

class chase_camera{

public:
	void reset(engine::perspective_camera& camera, const car& target);;
	void on_update(engine::perspective_camera& camera, const car& target, const engine::timestep& time_step);

private:
	glm::vec3 ideal_pos(const car& target) const;
	void look_at_car(engine::perspective_camera& camera, const car& target) const;
	glm::vec3 m_position{ 0.f };
};
