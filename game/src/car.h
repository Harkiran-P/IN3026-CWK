#pragma once
#include <engine.h>
class track;

class car{
public:
	car();
	~car() = default;

	// Update the car's position and heading based on user input and time step
	void on_update(const engine::timestep& ts);
	void keep_on_road(const track& road);

	void reset();

	// getters for the car's position, heading, speed, and forward direction
	const glm::vec3& position() const { return m_position; }
	float heading() const { return m_heading; }
	float speed() const { return m_speed; }
	glm::vec3 forward() const;

	const engine::ref<engine::game_object>& object() const { return m_object; }
	static engine::ref<car> create();

private:

	// throttle, brake/reverse or slow down with friction
	void update_speed(float dt, bool up, bool down);
	// steering scales with speed -> can't spin on the spot
	void update_heading(float dt, bool left, bool right);

	void apply_transform();

	engine::ref<engine::game_object> m_object;
	glm::vec3 m_position = { 0.0f, 0.0f, 0.0f };
	glm::vec3 m_start_position = { 0.0f, 0.0f, 0.0f };
	float m_heading = -1.5707963f;
	float m_speed = 0.0f;
	glm::vec3 m_knockback = { 0.0f, 0.0f, 0.0f }; 
	bool m_touching_edge = false;
	float m_steer = 0.0f;
};
