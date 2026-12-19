#pragma once
#include <engine.h>
#include <vector>

class car;
class track;

// Every light in the scene
class scene_lights
{
public:
	scene_lights(const car& target, const track& road, const std::vector<glm::vec3>& lamps);

	// Move the headlights with the car, dim the sun near the village and pick which lamps are lit
	void on_update(const car& target, const track& road);

	void submit(const engine::ref<engine::shader>& shader);

	static engine::ref<scene_lights> create(const car& target, const track& road, const std::vector<glm::vec3>& lamps);

private:
	void update_sun(float dusk);
	void update_lamps(const car& target);
	void update_headlights(const car& target, float dusk);

	std::vector<glm::vec3> m_lamp_positions;

	engine::DirectionalLight m_sun;
	std::vector<engine::PointLight> m_lamps;
	std::vector<engine::SpotLight> m_headlights;
};
