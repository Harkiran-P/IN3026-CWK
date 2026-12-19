#include "scene_lights.h"
#include "car.h"
#include "track.h"
#include "platform/opengl/gl_shader.h"
#include <algorithm>
#include <cmath>

namespace
{
	// matches MAX_POINT_LIGHTS & MAX_SPOT_LIGHTS in mesh.glsl
	constexpr size_t k_max_lamps = 2;
	constexpr size_t k_headlight_count = 2;

	// The sun fades from day to dusk over this distance before and after the village entrance
	constexpr float k_fade_distance = 40.f;
	const glm::vec3 k_sun_direction{ 1.f, -1.f, 0.f };
	const glm::vec3 k_day_colour{ 1.f, 1.f, 1.f };
	const glm::vec3 k_dusk_colour{ 1.f, 0.7f, 0.6f };
	constexpr float k_day_ambient = 0.25f;
	constexpr float k_dusk_ambient = 0.16f;
	constexpr float k_day_diffuse = 0.6f;
	constexpr float k_dusk_diffuse = 0.22f;

	const glm::vec3 k_lamp_colour{ 1.f, 0.62f, 0.28f };
	constexpr float k_lamp_brightness = 2.5f;
	constexpr float k_lamp_look_ahead = 15.f; // light the lamps around a point this far in front of the car

	const glm::vec3 k_headlight_colour{ 1.f, 0.95f, 0.8f };
	constexpr float k_day_headlights = 0.6f;
	constexpr float k_dusk_headlights = 2.2f;
	constexpr float k_headlight_angle = 24.f; 
	constexpr float k_headlight_tilt = -0.14f; 
	constexpr float k_headlight_forward = 1.6f;
	constexpr float k_headlight_side = 0.55f;
	constexpr float k_headlight_height = 0.6f;
}

scene_lights::scene_lights(const car& target, const track& road, const std::vector<glm::vec3>& lamps)
	: m_lamp_positions(lamps)
{
	m_sun.Direction = glm::normalize(k_sun_direction);

	engine::PointLight lamp;
	lamp.Color = k_lamp_colour;
	lamp.AmbientIntensity = 0.1f;
	lamp.DiffuseIntensity = k_lamp_brightness;
	lamp.Attenuation.Constant = 1.f;
	lamp.Attenuation.Linear = 0.05f;
	lamp.Attenuation.Exp = 0.03f;
	m_lamps.assign(std::min(k_max_lamps, m_lamp_positions.size()), lamp);

	engine::SpotLight headlight;
	headlight.Color = k_headlight_colour;
	headlight.Cutoff = std::cos(glm::radians(k_headlight_angle));
	headlight.Attenuation.Constant = 1.f;
	headlight.Attenuation.Linear = 0.02f;
	headlight.Attenuation.Exp = 0.002f;
	m_headlights.assign(k_headlight_count, headlight);

	on_update(target, road);
}

void scene_lights::on_update(const car& target, const track& road)
{
	// 0 = daylight in the forest & 1 = dusk in the village
	const float from_village = road.distance_along(target.position()) - road.city_start();
	const float dusk = glm::smoothstep(-k_fade_distance, k_fade_distance, from_village);

	update_sun(dusk);
	update_lamps(target);
	update_headlights(target, dusk);
}

void scene_lights::update_sun(float dusk)
{
	m_sun.Color = glm::mix(k_day_colour, k_dusk_colour, dusk);
	m_sun.AmbientIntensity = glm::mix(k_day_ambient, k_dusk_ambient, dusk);
	m_sun.DiffuseIntensity = glm::mix(k_day_diffuse, k_dusk_diffuse, dusk);
}

// light the lamps closest to where the car is heading
void scene_lights::update_lamps(const car& target)
{
	const glm::vec3 focus = target.position() + target.forward() * k_lamp_look_ahead;
	std::partial_sort(m_lamp_positions.begin(), m_lamp_positions.begin() + m_lamps.size(), m_lamp_positions.end(),
		[&focus](const glm::vec3& a, const glm::vec3& b) { return glm::distance(a, focus) < glm::distance(b, focus); });

	for (size_t i = 0; i < m_lamps.size(); ++i)
		m_lamps[i].Position = m_lamp_positions[i];
}

void scene_lights::update_headlights(const car& target, float dusk)
{
	const glm::vec3 up(0.f, 1.f, 0.f);
	const glm::vec3 forward = target.forward();
	const glm::vec3 right = glm::normalize(glm::cross(forward, up));
	const glm::vec3 front = target.position() + forward * k_headlight_forward + up * k_headlight_height;

	for (size_t i = 0; i < m_headlights.size(); ++i)
	{
		const float side = (i == 0) ? -1.f : 1.f;
		m_headlights[i].Position = front + right * side * k_headlight_side;
		m_headlights[i].Direction = glm::normalize(forward + up * k_headlight_tilt);
		m_headlights[i].DiffuseIntensity = glm::mix(k_day_headlights, k_dusk_headlights, dusk);
	}
}

void scene_lights::submit(const engine::ref<engine::shader>& shader)
{
	m_sun.submit(shader);

	for (size_t i = 0; i < m_lamps.size(); ++i)
		m_lamps[i].submit(shader, (uint32_t)i);
	for (size_t i = 0; i < m_headlights.size(); ++i)
		m_headlights[i].submit(shader, (uint32_t)i);

	auto gl_shader = std::dynamic_pointer_cast<engine::gl_shader>(shader);
	gl_shader->set_uniform("gNumPointLights", (int32_t)m_lamps.size());
	gl_shader->set_uniform("gNumSpotLights", (int32_t)m_headlights.size());
}

engine::ref<scene_lights> scene_lights::create(const car& target, const track& road, const std::vector<glm::vec3>& lamps)
{
	return std::make_shared<scene_lights>(target, road, lamps);
}
