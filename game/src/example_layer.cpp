#include "example_layer.h"
#include "platform/opengl/gl_shader.h"
#include "engine/renderer/mesh.h"

#include <glm/gtc/matrix_transform.hpp> // glm::translate, glm::rotate, glm::scale, glm::perspective
#include <glm/gtc/type_ptr.hpp>
#include "engine/events/key_event.h"
#include "engine/utils/track.h"
#include "mountain.h"

#include <cmath>
#include <random>

namespace
{
	constexpr float k_escape_depth = 20.f; // how far into the tunnel counts as escaped
}

example_layer::example_layer() 
    :m_2d_camera(-1.6f, 1.6f, -0.9f, 0.9f), 
    m_3d_camera((float)engine::application::window().width(), (float)engine::application::window().height(), 45.f, 0.1f, 300.f)


{
    // Hide the mouse 
    engine::application::window().hide_mouse_cursor();

	// Initialise audio and play background music
	m_audio_manager = engine::audio_manager::instance();
	m_audio_manager->init();
	m_audio_manager->load_sound("assets/audio/DST-impuretechnology.mp3", engine::sound_type::track, "music");  // Royalty free music from http://www.nosoapradio.us/
	m_audio_manager->play("music");
	m_audio_manager->pause("music");


	// Initialise the shaders, materials and lights
	auto mesh_shader = engine::renderer::shaders_library()->get("mesh");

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



	// Skybox credited in README.txt
	m_skybox = engine::skybox::create(150.f,
		{ engine::texture_2d::create("assets/textures/skybox/Sunset/front.png", true),
		  engine::texture_2d::create("assets/textures/skybox/Sunset/right.png", true),
		  engine::texture_2d::create("assets/textures/skybox/Sunset/back.png", true),
		  engine::texture_2d::create("assets/textures/skybox/Sunset/left.png", true),
		  engine::texture_2d::create("assets/textures/skybox/Sunset/up.png", true),
		  engine::texture_2d::create("assets/textures/skybox/Sunset/down.png", true)
		});

	m_car = car::create();
	m_chase_camera.reset(m_3d_camera, *m_car);

	// Load the terrain texture and create a terrain mesh. Create a terrain object. Set its properties
	std::vector<engine::ref<engine::texture_2d>> terrain_textures = { engine::texture_2d::create("assets/textures/asphalt.jpg", false) };
	engine::ref<engine::terrain> terrain_shape = engine::terrain::create(200.f, 0.5f, 200.f);
	auto terrain_vertices = terrain_shape->mesh()->vertices();
	const auto terrain_indices = terrain_shape->mesh()->indices();
	for (uint32_t i = 16; i <= 19; ++i)
		terrain_vertices[i].tex_coords *= 100.f;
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
	m_physics_manager = engine::bullet_manager::create(m_game_objects);

	m_track = track::create();

	m_kaiju = kaiju::create(*m_track);

	auto rock = engine::texture_2d::create("assets/textures/mountain.jpg", false); 
	std::mt19937 rng(42); 
	std::uniform_real_distribution<float> rand_radius(12.f, 30.f);
	std::uniform_real_distribution<float> rand_height(1.0f, 1.8f); 
	std::uniform_real_distribution<float> rand_spin(0.f, glm::two_pi<float>());

	const auto& samples = m_track->samples();
	const float hw = m_track->half_width();

	std::vector<avoid_circle> mountain_areas;

	for (size_t i = 0; i < samples.size(); i += 25) 
	{
		const road_point& s = samples[i];
		if (m_track->get_zone(s.distance) != zone::forest) break;

		for (float side : { -1.f, 1.f })
		{
			float radius = rand_radius(rng);
			const glm::vec3 centre = s.position + s.side * side * (hw + 3.f + radius);

			// Keep clear of every part of the road (important on the switchbacks)
			const float clearance = m_track->dist_from_centre(centre) - hw - 2.f;
			radius = glm::min(radius, clearance);
			if (radius < 6.f) continue; // too tight a spot, so skip it

			// Stay on the terrain
			if (std::abs(centre.x) + radius > 195.f || std::abs(centre.z) + radius > 195.f) continue;

			engine::game_object_properties props;
			props.meshes = { mountain::create(radius, radius * rand_height(rng))->mesh() };
			props.textures = { rock };
			props.position = glm::vec3(centre.x, 0.5f, centre.z);
			props.rotation_axis = glm::vec3(0.f, 1.f, 0.f);
			props.rotation_amount = rand_spin(rng); // vary where the texture seam is
			props.is_static = true;
			m_mountains.push_back(engine::game_object::create(props));

			mountain_areas.push_back({ centre, radius });
		}
	}
	std::cout << "Mountains placed: " << m_mountains.size() << "\n";

	roadside_settings sign_settings;
	sign_settings.model_path = "assets/models/Prop_StopSign/Prop_StopSign/fbx/Prop_StopSign.fbx";
	sign_settings.count = 10;
	sign_settings.height = 2.2f;
	m_stop_signs = roadside::create(*m_track, sign_settings);

	roadside_settings tree_settings;
	tree_settings.model_path = "assets/models/Tree/PineTree_1.fbx";
	tree_settings.count = 400;
	tree_settings.height = 8.f;
	tree_settings.min_scale = 0.7f;
	tree_settings.max_scale = 1.4f;
	tree_settings.margin = 2.f;
	tree_settings.spread = 30.f;
	tree_settings.forest_only = true;
	tree_settings.seed = 11;
	tree_settings.avoid = mountain_areas;
	m_trees = roadside::create(*m_track, tree_settings);
	m_village = village::create(*m_track, mountain_areas);

	m_hud = hud::create();
}


example_layer::~example_layer() {}

void example_layer::on_update(const engine::timestep& time_step) 
{
	if (m_state != game_state::playing) 
		return;

	m_time += time_step.seconds();

	m_car->on_update(time_step);
	m_car->keep_on_road(*m_track);

	const float car_distance = m_track->distance_along(m_car->position());

	m_kaiju->on_update(time_step.seconds(), *m_track, car_distance);
	if (m_kaiju->has_caught())
		m_state = game_state::caught;
	else if (car_distance >= m_track->tunnel_start() + k_escape_depth)
		m_state = game_state::escaped;

	static zone last_zone = zone::forest;
	const zone current = m_track->get_zone(m_track->distance_along(m_car->position()));
	if (current != last_zone) {
		std::cout << "Zone: " << zone_name(current) << "\n";
		last_zone = current;
	}

	m_chase_camera.on_update(m_3d_camera, *m_car, time_step);

	m_rear_mirror.on_update(*m_car);

	m_physics_manager->dynamics_world_update(m_game_objects, double(time_step));

	m_audio_manager->update_with_camera(m_3d_camera);
}

void example_layer::on_render()
{
	engine::render_command::clear_color({ 0.2f, 0.3f, 0.3f, 1.0f });
	engine::render_command::clear();

	render_scene(m_3d_camera);

	// Draw the world again, looking backwards, inside the mirror
	if (m_state == game_state::playing)
	{
		m_rear_mirror.begin();
		render_scene(m_rear_mirror.camera());
		m_rear_mirror.end();
	}

	// Render text
	if (m_state == game_state::intro)
		m_hud->render_intro();
	else if (m_state == game_state::playing)
		m_hud->render_timer(m_time);
	else if (m_state == game_state::escaped)
		m_hud->render_end(m_time);
	else
		m_hud->render_caught(m_time);
}

// Draws the whole 3D world from the given camera
void example_layer::render_scene(engine::perspective_camera& camera)
{
	// Set up  shader. (renders textures and materials)
	const auto mesh_shader = engine::renderer::shaders_library()->get("mesh");
	engine::renderer::begin_scene(camera, mesh_shader);

	// Set up some of the scene's parameters in the shader
	std::dynamic_pointer_cast<engine::gl_shader>(mesh_shader)->set_uniform("gEyeWorldPos", camera.position());

	// Position the skybox centred on the camera and render it
	glm::mat4 skybox_transform(1.0f);
	skybox_transform = glm::translate(skybox_transform, camera.position());
	for (const auto& texture : m_skybox->textures())
	{
		texture->bind();
	}
	auto gl_mesh_shader = std::dynamic_pointer_cast<engine::gl_shader>(mesh_shader);
	gl_mesh_shader->set_uniform("lighting_on", false);
	engine::renderer::submit(mesh_shader, m_skybox, skybox_transform);
	gl_mesh_shader->set_uniform("lighting_on", true);

	engine::renderer::submit(mesh_shader, m_terrain);

	m_track->render(mesh_shader);

	for (const auto& m : m_mountains)
		engine::renderer::submit(mesh_shader, m);

	m_stop_signs->render(mesh_shader);
	m_trees->render(mesh_shader);

	m_village->render(mesh_shader);

	engine::renderer::submit(mesh_shader, m_car->object());
	engine::renderer::submit(mesh_shader, m_kaiju->object());
	engine::renderer::end_scene();
}

void example_layer::restart()
{
	m_car->reset();
	m_kaiju->reset(*m_track);
	m_chase_camera.reset(m_3d_camera, *m_car);
	m_time = 0.f;
	m_state = game_state::playing;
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
		if (e.key_code() == engine::key_codes::KEY_R && m_state != game_state::intro)
		{
			restart();
		}
    } 
}

