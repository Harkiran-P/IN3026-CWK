#pragma once
#include <engine.h>

class example_layer : public engine::layer
{
public:
	example_layer();
	~example_layer();

	void on_update(const engine::timestep& time_step) override;
	void on_render() override;
	void on_event(engine::event& event) override;

private:
	engine::ref<engine::skybox>			m_skybox{};
	engine::ref<engine::game_object>	m_terrain{};
	engine::ref<engine::game_object>	m_tofu_car{};

	engine::DirectionalLight            m_directionalLight;

	std::vector<engine::ref<engine::game_object>>     m_game_objects{};

	engine::ref<engine::bullet_manager> m_physics_manager{};
	engine::ref<engine::audio_manager>  m_audio_manager{};
	engine::ref<engine::text_manager>	m_text_manager{};

	engine::orthographic_camera       m_2d_camera;
	engine::perspective_camera        m_3d_camera;
	glm::vec3 m_3d_camera_position{ 0.f };
	void update_3d_camera(const engine::timestep& time_step);

	void update_car_pos(const engine::timestep& time_step);

	glm::vec3 m_car_position{ 0.f };
	float m_car_speed{ 0.f };
	float m_car_heading{ 0.f };

	std::vector<engine::ref<engine::game_object>> m_roadtiles{};
	std::vector<engine::ref<engine::game_object>> m_signs{};

	enum class game_state
	{
		intro,
		playing
	};
	game_state m_state{ game_state::intro };
	void render_intro_screen();
};
