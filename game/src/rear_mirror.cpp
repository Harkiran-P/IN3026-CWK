#include "rear_mirror.h"
#include "car.h"

namespace
{
	// Mirror size and position as fractions of the window
	constexpr float k_width = 0.42f;
	constexpr float k_height = 0.24f;
	constexpr float k_top_gap = 0.03f;
	constexpr uint32_t k_border = 4; // frame thickness in pixels

	constexpr float k_fov = 50.f;         // tall enough to fit the kaiju when it is close
	constexpr float k_back_offset = 1.6f; // just behind the rear bumper
	constexpr float k_eye_height = 1.5f;
	constexpr float k_tilt_up = 0.3f;    

	float window_width() { return (float)engine::application::window().width(); }
	float window_height() { return (float)engine::application::window().height(); }
}

rear_mirror::rear_mirror()
	: m_camera(-window_width() * k_width, window_height()* k_height, k_fov, 0.1f, 300.f)
{
}

void rear_mirror::on_update(const car& target)
{
	const glm::vec3 back = -target.forward();
	const glm::vec3 eye = target.position() + back * k_back_offset + glm::vec3(0.f, k_eye_height, 0.f);
	m_camera.set_view_matrix(eye, eye + back + glm::vec3(0.f, k_tilt_up, 0.f));
}

void rear_mirror::begin() const
{
	const uint32_t width = (uint32_t)(window_width() * k_width);
	const uint32_t height = (uint32_t)(window_height() * k_height);
	const uint32_t x = (uint32_t)((window_width() - width) / 2.f);
	const uint32_t y = (uint32_t)(window_height() * (1.f - k_top_gap)) - height;

	// Black frame, then a fresh depth buffer inside it so the mirror draws over the main view
	engine::render_command::clear_color({ 0.f, 0.f, 0.f, 1.f });
	engine::render_command::clear_region(x - k_border, y - k_border, width + 2 * k_border, height + 2 * k_border);

	engine::render_command::resize_viewport(x, y, width, height);
	engine::render_command::set_mirrored(true);
}

// Go back to drawing on the whole window
void rear_mirror::end() const
{
	engine::render_command::set_mirrored(false);
	engine::render_command::resize_viewport(0, 0, (uint32_t)window_width(), (uint32_t)window_height());
}
