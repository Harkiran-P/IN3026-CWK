#include "example_layer.h"
#include "platform/opengl/gl_shader.h"
#include "engine/renderer/mesh.h"

#include <glm/gtc/matrix_transform.hpp> // glm::translate, glm::rotate, glm::scale, glm::perspective
#include <glm/gtc/type_ptr.hpp>
#include "engine/events/key_event.h"
#include "engine/utils/track.h"
#include "road_shape.h"
#include <random>
#include <cmath>

namespace
{
	// Car handling values
	constexpr float k_max_speed = 12.f;  // top speed
	constexpr float k_max_reverse = 5.f;   // top reverse speed
	constexpr float k_acceleration = 8.f;   //  while holding up (or down when reversing)
	constexpr float k_brake = 14.f;  // while holding down but still moving forward
	constexpr float k_friction = 4.f;   // slow-down
	constexpr float k_turn_rate = 1.8f;  // radians per second at top speed
	constexpr float k_world_limit = 45.f;  // keep the car on the terrain

	//camera values
	constexpr float k_camera_distance = 6.f;  // distance behind the car
	constexpr float k_camera_height = 1.5f;   // height of the camera above the car
	constexpr float k_cam_look = 1.f;  // how far ahead of the car the camera looks
	constexpr float k_camera_smooth = 5.f;  // smoothing factor for camera movement
}

example_layer::example_layer() 
    :m_2d_camera(-1.6f, 1.6f, -0.9f, 0.9f), 
    m_3d_camera((float)engine::application::window().width(), (float)engine::application::window().height())


{
    // Hide the mouse and lock it inside the window
    //engine::input::anchor_mouse(true);
    engine::application::window().hide_mouse_cursor();

	// Initialise audio and play background music
	m_audio_manager = engine::audio_manager::instance();
	m_audio_manager->init();
	m_audio_manager->load_sound("assets/audio/DST-impuretechnology.mp3", engine::sound_type::track, "music");  // Royalty free music from http://www.nosoapradio.us/
	m_audio_manager->play("music");
	m_audio_manager->pause("music");


	// Initialise the shaders, materials and lights
	auto mesh_shader = engine::renderer::shaders_library()->get("mesh");
	auto text_shader = engine::renderer::shaders_library()->get("text_2D");

	m_directionalLight.Color = glm::vec3(1.0f, 1.0f, 1.0f);
	m_directionalLight.AmbientIntensity = 0.25f;
	m_directionalLight.DiffuseIntensity = 0.6f;
	m_directionalLight.Direction = glm::normalize(glm::vec3(1.0f, -1.0f, 0.0f));

	// set color texture unit
	std::dynamic_pointer_cast<engine::gl_shader>(mesh_shader)->bind();
	std::dynamic_pointer_cast<engine::gl_shader>(mesh_shader)->set_uniform("lighting_on", true);
	std::dynamic_pointer_cast<engine::gl_shader>(mesh_shader)->set_uniform("gColorMap", 0);
	m_directionalLight.submit(mesh_shader);
	std::dynamic_pointer_cast<engine::gl_shader>(mesh_shader)->set_uniform("gMatSpecularIntensity", 1.f);
	std::dynamic_pointer_cast<engine::gl_shader>(mesh_shader)->set_uniform("gSpecularPower", 10.f);
	std::dynamic_pointer_cast<engine::gl_shader>(mesh_shader)->set_uniform("transparency", 1.0f);

	std::dynamic_pointer_cast<engine::gl_shader>(text_shader)->bind();
	std::dynamic_pointer_cast<engine::gl_shader>(text_shader)->set_uniform("projection",
		glm::ortho(0.f, (float)engine::application::window().width(), 0.f,
		(float)engine::application::window().height()));


	// Skybox credited in README.txt
	m_skybox = engine::skybox::create(50.f,
		{ engine::texture_2d::create("assets/textures/skybox/Sunset/front.png", true),
		  engine::texture_2d::create("assets/textures/skybox/Sunset/right.png", true),
		  engine::texture_2d::create("assets/textures/skybox/Sunset/back.png", true),
		  engine::texture_2d::create("assets/textures/skybox/Sunset/left.png", true),
		  engine::texture_2d::create("assets/textures/skybox/Sunset/up.png", true),
		  engine::texture_2d::create("assets/textures/skybox/Sunset/down.png", true)
		});

	// Load the Tofu Car model and create a game object.
	engine::ref<engine::model> tofu_car_model = engine::model::create("assets/models/Tofu Car [fbx]/Tofu Car.fbx");
	engine::game_object_properties tofu_car_props;
	tofu_car_props.meshes = tofu_car_model->meshes();
	tofu_car_props.textures = tofu_car_model->textures();
	tofu_car_props.mesh_materials = tofu_car_model->mesh_materials();
	float tofu_car_scale = 3.f / glm::max(tofu_car_model->size().x,
		glm::max(tofu_car_model->size().y, tofu_car_model->size().z));
	tofu_car_props.position = { -2.f, 0.5f + tofu_car_model->size().y * tofu_car_scale / 2.f, -5.f };
	tofu_car_props.scale = glm::vec3(tofu_car_scale);
	tofu_car_props.bounding_shape = tofu_car_model->size() / 2.f * tofu_car_scale;
	m_tofu_car = engine::game_object::create(tofu_car_props);
	m_tofu_car->set_offset(tofu_car_model->offset());

	m_car_position = m_tofu_car->position();

	// place camera behind the car
	glm::vec3 car_position = m_tofu_car->position();
	m_3d_camera.set_view_matrix(car_position + glm::vec3(6.f,1.5f,0.f), car_position + glm::vec3(-1.f,0.f,0.f));
	m_3d_camera_position = car_position + glm::vec3(6.f, 1.5f, 0.f);

	// Load the terrain texture and create a terrain mesh. Create a terrain object. Set its properties
	std::vector<engine::ref<engine::texture_2d>> terrain_textures = { engine::texture_2d::create("assets/textures/asphalt.jpg", false) };
	engine::ref<engine::terrain> terrain_shape = engine::terrain::create(100.f, 0.5f, 100.f);
	auto terrain_vertices = terrain_shape->mesh()->vertices();
	const auto terrain_indices = terrain_shape->mesh()->indices();
	for (uint32_t i = 16; i <= 19; ++i)
		terrain_vertices[i].tex_coords *= 50.f;
	auto terrain_mesh = engine::mesh::create(terrain_vertices, terrain_indices);
	engine::game_object_properties terrain_props;
	terrain_props.meshes = { terrain_mesh };
	terrain_props.textures = terrain_textures;
	terrain_props.is_static = true;
	terrain_props.type = 0;
	terrain_props.bounding_shape = glm::vec3(100.f, 0.5f, 10.f);
	terrain_props.restitution = 0.92f;
	m_terrain = engine::game_object::create(terrain_props);

	m_game_objects.push_back(m_terrain);
	//m_game_objects.push_back(m_tree);
	//m_game_objects.push_back(m_pickup);
	m_physics_manager = engine::bullet_manager::create(m_game_objects);

	const float road_centre = 30.f;   // distance from the middle of the level to the middle of the road
	engine::ref<road_shape> road = road_shape::create();
	engine::ref<engine::texture_2d> road_texture = engine::texture_2d::create("assets/textures/road.png", true);  

	struct tile_placement { glm::vec3 position; float yaw; };
	std::vector<tile_placement> tiles;
	for (int i = -3; i <= 3; ++i)   // north and south rows run the full width, including the corners
	{
		tiles.push_back({ { i * 10.f, 0.55f, -road_centre }, 0.f });
		tiles.push_back({ { i * 10.f, 0.55f,  road_centre }, 0.f });
	}
	for (int i = -2; i <= 2; ++i)   // east and west columns fit between them, turned 90 degrees
	{
		tiles.push_back({ { road_centre, 0.55f, i * 10.f }, glm::radians(90.f) });
		tiles.push_back({ { -road_centre, 0.55f, i * 10.f }, glm::radians(90.f) });
	}
	for (const auto& t : tiles)
	{
		engine::game_object_properties props;
		props.meshes = { road->mesh() };
		props.textures = { road_texture };
		props.position = t.position;
		props.scale = glm::vec3(2.f);
		props.rotation_axis = glm::vec3(0.f, 1.f, 0.f);
		props.rotation_amount = t.yaw;
		props.is_static = true;
		m_roadtiles.push_back(engine::game_object::create(props));
	}

	// Stop signs (loaded mesh) at random points beside the road, facing it
	const float road_half_width = 5.f;
	engine::ref<engine::model> stop_model = engine::model::create("assets/models/Prop_StopSign/Prop_StopSign/fbx/Prop_StopSign.fbx");
	const float k_sign_height = 2.2f;      // world height of a sign
	const float k_sign_yaw_offset = 0.f;   // add glm::radians(90.f) or 180.f if the signs face the wrong way
	const float stop_scale = k_sign_height / glm::max(stop_model->size().x,
		glm::max(stop_model->size().y, stop_model->size().z));

	std::mt19937 rng(7);  // fixed seed gives the same layout every run; change the number for a new one
	std::uniform_real_distribution<float> scale_range(0.8f, 1.3f);
	std::uniform_int_distribution<int> side_pick(0, 3);
	std::uniform_int_distribution<int> inside_pick(0, 1);

	// Outward direction (x, z) of each side of the loop: north, south, east, west
	const glm::vec2 outward[4] = { { 0.f, -1.f },{ 0.f, 1.f },{ 1.f, 0.f },{ -1.f, 0.f } };
	const float margin = 2.5f;  // gap between the road edge and the sign

	for (int i = 0; i < 10; ++i)
	{
		const glm::vec2 n = outward[side_pick(rng)];
		const bool outside = (inside_pick(rng) == 0);
		const float dist = outside ? road_centre + road_half_width + margin
			: road_centre - road_half_width - margin;

		// Random point along that side, kept within the length of the side
		std::uniform_real_distribution<float> along(-dist, dist);
		const glm::vec2 tangent(-n.y, n.x);
		const glm::vec2 xz = n * dist + tangent * along(rng);
		const glm::vec2 face = outside ? -n : n;   // face the road

		const float s = stop_scale * scale_range(rng);
		const float yaw = std::atan2(face.x, face.y) + k_sign_yaw_offset;

		// to make the sign turn on the spot (same fix as the car)
		const glm::vec3 o = stop_model->offset() * s;
		const float c = std::cos(yaw), sn = std::sin(yaw);
		const glm::vec3 rotated_offset(c * o.x + sn * o.z, o.y, -sn * o.x + c * o.z);
		const glm::vec3 centre(xz.x, 0.5f + stop_model->size().y * s / 2.f, xz.y);

		engine::game_object_properties props;
		props.meshes = stop_model->meshes();
		props.textures = stop_model->textures();
		props.mesh_materials = stop_model->mesh_materials();
		props.position = centre - rotated_offset + o;
		props.scale = glm::vec3(s);
		props.rotation_axis = glm::vec3(0.f, 1.f, 0.f);
		props.rotation_amount = yaw;
		props.is_static = true;
		auto stop_sign = engine::game_object::create(props);
		stop_sign->set_offset(stop_model->offset());
		m_signs.push_back(stop_sign);
	}

	m_text_manager = engine::text_manager::create();
}


example_layer::~example_layer() {}

void example_layer::on_update(const engine::timestep& time_step) 
{
	// m_3d_camera.on_update(time_step);
	if (m_state == game_state::intro)
		return;

	update_car_pos(time_step);
	update_3d_camera(time_step);

	m_physics_manager->dynamics_world_update(m_game_objects, double(time_step));

	m_audio_manager->update_with_camera(m_3d_camera);
}

void example_layer::update_car_pos(const engine::timestep& time_step)
{
	const float dt = time_step.seconds();
	const bool up = engine::input::key_pressed(engine::key_codes::KEY_UP);
	const bool down = engine::input::key_pressed(engine::key_codes::KEY_DOWN);
	const bool left = engine::input::key_pressed(engine::key_codes::KEY_LEFT);
	const bool right = engine::input::key_pressed(engine::key_codes::KEY_RIGHT);

	// Throttle, brake/reverse or roll to a stop with friction
	if (up)
		m_car_speed += k_acceleration * dt;
	else if (down)
		m_car_speed -= (m_car_speed > 0.f ? k_brake : k_acceleration) * dt;
	else
	{
		const float drag = k_friction * dt;
		if (m_car_speed > drag)
			m_car_speed -= drag;
		else if (m_car_speed < -drag)
			m_car_speed += drag;
		else
			m_car_speed = 0.f;
	}
	m_car_speed = glm::clamp(m_car_speed, -k_max_reverse, k_max_speed);

	// Steering scales with speed so the car cannot spin on the spot and flips when reversing
	float steer = 0.f;
	if (left)  steer += 1.f;
	if (right) steer -= 1.f;
	m_car_heading += steer * k_turn_rate * (m_car_speed / k_max_speed) * dt;

	// Move along the heading 
	const glm::vec3 forward(-std::cos(m_car_heading), 0.f, std::sin(m_car_heading));
	m_car_position += forward * m_car_speed * dt;
	m_car_position.x = glm::clamp(m_car_position.x, -k_world_limit, k_world_limit);
	m_car_position.z = glm::clamp(m_car_position.z, -k_world_limit, k_world_limit);

	//pivots around its centre instead of swinging around the model origin.
	const glm::vec3 o = m_tofu_car->offset() * m_tofu_car->scale();
	const float c = std::cos(m_car_heading), s = std::sin(m_car_heading);
	const glm::vec3 rotated_offset(c * o.x + s * o.z, o.y, -s * o.x + c * o.z);

	m_tofu_car->set_rotation_amount(m_car_heading);
	m_tofu_car->set_position(m_car_position - rotated_offset + o);
}

void example_layer::update_3d_camera(const engine::timestep& time_step)
{
	const glm::vec3 forward(-std::cos(m_car_heading), 0.f, std::sin(m_car_heading));
	const glm::vec3 target_pos = m_car_position - forward * k_camera_distance + glm::vec3(0.f, k_camera_height, 0.f);
	const float blend = 1.f - std::exp(-k_friction * time_step.seconds());
	m_3d_camera_position += (target_pos - m_3d_camera_position) * blend;
	m_3d_camera.set_view_matrix(m_3d_camera_position, m_car_position + forward * k_cam_look);
}

void example_layer::on_render() 
{
    engine::render_command::clear_color({0.2f, 0.3f, 0.3f, 1.0f}); 
    engine::render_command::clear();

	// Set up  shader. (renders textures and materials)
	const auto mesh_shader = engine::renderer::shaders_library()->get("mesh");
	engine::renderer::begin_scene(m_3d_camera, mesh_shader);

	// Set up some of the scene's parameters in the shader
	std::dynamic_pointer_cast<engine::gl_shader>(mesh_shader)->set_uniform("gEyeWorldPos", m_3d_camera.position());

	// Position the skybox centred on the player and render it
	glm::mat4 skybox_transform(1.0f);
	skybox_transform = glm::translate(skybox_transform, m_3d_camera.position());
	for (const auto& texture : m_skybox->textures())
	{
		texture->bind();
	}
	auto gl_mesh_shader = std::dynamic_pointer_cast<engine::gl_shader>(mesh_shader);
	gl_mesh_shader->set_uniform("lighting_on", false);
	engine::renderer::submit(mesh_shader, m_skybox, skybox_transform);
	gl_mesh_shader->set_uniform("lighting_on", true);

	engine::renderer::submit(mesh_shader, m_terrain);

	for (const auto& t: m_roadtiles)
	{
		engine::renderer::submit(mesh_shader, t);
	}

	for (const auto& s : m_signs)
	{
		engine::renderer::submit(mesh_shader, s);
	}

	engine::renderer::submit(mesh_shader, m_tofu_car);

	engine::renderer::end_scene();

	// Render text
	if (m_state == game_state::intro)
		render_intro_screen();
} 

void example_layer::render_intro_screen()
{
	const auto text_shader = engine::renderer::shaders_library()->get("text_2D");
	const float w = (float)engine::application::window().width();
	const float h = (float)engine::application::window().height();

	// Draw a line centred across the window, with a dark shadow behind it so it reads over the sky
	auto centred = [&](const std::string& text, float y, float scale, glm::vec4 colour)
		{
			const float x = (w - m_text_manager->text_width(text, scale)) / 2.f;
			m_text_manager->render_text(text_shader, text, x, y, scale, colour);
			m_text_manager->render_text(text_shader, text, x+3.f, y-3.f, scale, glm::vec4(0.f, 0.f, 0.f, 1.f));
		};

	// The title is sized to fill about 60% of the window width
	const std::string title = "ESCAPE THE KAIJU";
	const float title_scale = 0.6f * w / m_text_manager->text_width(title, 1.f);
	const float line_scale = title_scale * 0.35f;

	centred(title, h * 0.58f, title_scale, glm::vec4(1.f, 0.5f, 0.f, 1.f));
	centred("Arrow keys to move the car", h * 0.22f, line_scale, glm::vec4(1.f, 1.f, 1.f, 1.f));
	centred("Press ENTER to start", h * 0.13f, line_scale, glm::vec4(1.f, 1.f, 1.f, 1.f));
}

void example_layer::on_event(engine::event& event) 
{ 
    if(event.event_type() == engine::event_type_e::key_pressed) 
    { 
        auto& e = dynamic_cast<engine::key_pressed_event&>(event); 
        if(e.key_code() == engine::key_codes::KEY_TAB) 
        { 
            engine::render_command::toggle_wireframe();
        }
		if (e.key_code() == engine::key_codes::KEY_ENTER && m_state == game_state::intro)
		{
			m_state = game_state::playing;
		}
    } 
}

