#pragma once
#include <engine.h>
#include "game_state.h"

class hud
{
public:
	hud();

	void render_intro() const;

	void render_timer(float seconds) const; 
	void render_end(float seconds) const;
	void render_caught(float seconds) const;
	static engine::ref<hud> create();


private:
	void draw_shadow(const std::string& text, float x, float y, float scale, const glm::vec4& colour) const;
	void draw_centred(const std::string& text, float y, float scale, const glm::vec4& colour) const;
	float title_scale() const;
	engine::ref<engine::text_manager> m_text_manager{};
	engine::ref<engine::shader> m_text_shader{};
};
