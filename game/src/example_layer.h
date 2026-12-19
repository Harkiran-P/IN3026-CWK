#pragma once
#include <engine.h>
#include "car.h"
#include "chase_camera.h"
#include "track.h"
#include "roadside.h"
#include "game_state.h"
#include "hud.h"
#include "kaiju.h"
#include "rear_mirror.h"
#include "village.h"
#include "scene_lights.h"

class example_layer : public engine::layer
{
public:
	example_layer();
	~example_layer();

	void on_update(const engine::timestep& time_step) override;
	void on_render() override;
	void on_event(engine::event& event) override;

private:
	void restart();
	void render_scene(engine::perspective_camera& camera); 
	engine::ref<engine::skybox>			m_skybox{};
	engine::ref<engine::game_object>	m_terrain{};
	engine::ref<car>					m_car{};
	engine::ref<kaiju> m_kaiju{};
	engine::ref<track> 				m_track{};
	std::vector<engine::ref<engine::game_object>> m_mountains;
	engine::ref<hud> m_hud{};

	engine::ref<roadside> 			m_stop_signs;
	engine::ref<roadside> m_trees;
	engine::ref<village> m_village;

	engine::ref<scene_lights> m_lights;

	std::vector<engine::ref<engine::game_object>>     m_game_objects{};

	engine::ref<engine::bullet_manager> m_physics_manager{};
	engine::ref<engine::audio_manager>  m_audio_manager{};
	engine::ref<engine::text_manager>	m_text_manager{};

	engine::orthographic_camera       m_2d_camera;
	engine::perspective_camera        m_3d_camera;
	rear_mirror                       m_rear_mirror;
	chase_camera                      m_chase_camera;

	game_state m_state{ game_state::intro };

	float m_time = 0.f;

};
