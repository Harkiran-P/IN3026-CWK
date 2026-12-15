#include "hud.h"
#include "platform/opengl/gl_shader.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cstdio>

namespace {
	const glm::vec4 k_title_colour{ 1.f, 0.5f, 0.f, 1.f };
	const glm::vec4 k_text_colour{ 1.f, 1.f, 1.f, 1.f };
	const glm::vec4 k_shadow_colour{ 0.f, 0.f, 0.f, 1.f };

	constexpr float k_shadow_offset = 3.f;
	constexpr float k_title_width = 0.6f;
	constexpr float k_line_scale = 0.35f;
	constexpr float k_title_y = 0.58f;
	constexpr float k_controls_y = 0.22f;
	constexpr float k_start_y = 0.13f;
}

hud::hud()
{
	m_text_manager = engine::text_manager::create();
	m_text_shader = engine::renderer::shaders_library()->get("text_2D");

	const float w = (float)engine::application::window().width();
	const float h = (float)engine::application::window().height();
	auto gl_text_shader = std::dynamic_pointer_cast<engine::gl_shader>(m_text_shader);
	gl_text_shader->bind();
	gl_text_shader->set_uniform("projection", glm::ortho(0.f, w, 0.f, h));
}
void hud::render_intro() const
{
	const float w = (float)engine::application::window().width();
	const float h = (float)engine::application::window().height();

	const std::string title = "ESCAPE THE KAIJU";
	const float title_scale = k_title_width * w / m_text_manager->text_width(title, 1.f);
	const float line_scale = title_scale * k_line_scale;

	draw_centred(title, h * k_title_y, title_scale, k_title_colour);
	draw_centred("Arrow keys to move the car", h * k_controls_y, line_scale, k_text_colour);
	draw_centred("Arrow keys: drive   R: restart   ESC: quit", h * k_controls_y, line_scale, k_text_colour);
	draw_centred("Press ENTER to start", h * k_start_y, line_scale, k_text_colour);
}

float hud::title_scale() const
{
	const float w = (float)engine::application::window().width();
	return k_title_width * w / m_text_manager->text_width("ESCAPE THE KAIJU", 1.f);
}

// Elapsed time in the top-left corner while playing
void hud::render_timer(float seconds) const
{
	const float h = (float)engine::application::window().height();
	char text[32];
	std::snprintf(text, sizeof(text), "Time: %.1f s", seconds);
	draw_shadow(text, 20.f, h - 60.f, title_scale() * k_line_scale, k_text_colour);
}

// End screen with the final time
void hud::render_end(float seconds) const
{
	const float h = (float)engine::application::window().height();
	const float line_scale = title_scale() * k_line_scale;
	char text[32];
	std::snprintf(text, sizeof(text), "Your time: %.1f s", seconds);

	draw_centred("YOU ESCAPED!", h * k_title_y, title_scale(), k_title_colour);
	draw_centred(text, h * 0.42f, line_scale * 1.4f, k_text_colour);
	draw_centred("The kaiju couldn't fit in the tunnel!", h * k_controls_y, line_scale, k_text_colour);
	draw_centred("Press R to play again", h * k_start_y, line_scale, k_text_colour);
}

// Game over screen when the kaiju catches the car
void hud::render_caught(float seconds) const
{
	const float h = (float)engine::application::window().height();
	const float line_scale = title_scale() * k_line_scale;
	char text[32];
	std::snprintf(text, sizeof(text), "You survived %.1f s", seconds);

	draw_centred("THE KAIJU GOT YOU!", h * k_title_y, title_scale(), k_title_colour);
	draw_centred(text, h * 0.42f, line_scale * 1.4f, k_text_colour);
	draw_centred("Press R to try again", h * k_start_y, line_scale, k_text_colour);
}

void hud::draw_shadow(const std::string& text, float x, float y, float scale, const glm::vec4& colour) const
{
	m_text_manager->render_text(m_text_shader, text, x + k_shadow_offset, y - k_shadow_offset, scale, k_shadow_colour);
	m_text_manager->render_text(m_text_shader, text, x, y, scale, colour);
}

void hud::draw_centred(const std::string& text, float y, float scale, const glm::vec4& colour) const
{
	const float w = (float)engine::application::window().width();
	const float x = (w - m_text_manager->text_width(text, scale)) / 2.f;
	draw_shadow(text, x, y, scale, colour);
}

engine::ref<hud> hud::create()
{
	return std::make_shared<hud>();
}
