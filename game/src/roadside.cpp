#include "roadside.h"
#include "track.h"
#include "transform_utils.h"
#include <cmath>

namespace {
	constexpr float k_ground_height = 0.5f;
	constexpr int k_max_attempts = 60;
}

roadside::roadside(const track& track, const roadside_settings& settings)
	:m_settings(settings), m_rng(settings.seed)
{
	m_model = engine::model::create(settings.model_path);
	m_base_scale = settings.height / glm::max(m_model->size().x,
		glm::max(m_model->size().y, m_model->size().z));
	spawn(track, settings.count);
}

void roadside::spawn(const track& track, int count)
{
	for (int i = 0; i < count; ++i)
		spawn_one(track);
}

void roadside::spawn_one(const track& track) {
	const auto& samples = track.samples();
	std::uniform_int_distribution<size_t> pick(0, samples.size() - 1);
	std::uniform_int_distribution<int> side_pick(0, 1);
	std::uniform_real_distribution<float> extra(0.f, m_settings.spread);
	const float min_dist = track.half_width() + m_settings.margin;

	for (int attempt = 0; attempt < k_max_attempts; ++attempt) {
		const road_point& rp = samples[pick(m_rng)];
		if (m_settings.forest_only && track.get_zone(rp.distance) != zone::forest)
			continue;

		const glm::vec3 away = rp.side * (side_pick(m_rng) == 0 ? 1.f : -1.f);
		const glm::vec3 base = rp.position + away * (min_dist + extra(m_rng));

		if (track.dist_from_centre(base) < min_dist)
			continue;

		bool blocked = false;
		for (const avoid_circle& c : m_settings.avoid)
		{
			if (glm::length(glm::vec2(base.x - c.centre.x, base.z - c.centre.z)) < c.radius + 1.f)
			{
				blocked = true;
				break;
			}
		}
		if (blocked)
			continue;

		place_object(base, -away);
		return;
	}
}

void roadside::place_object(const glm::vec3& base, const glm::vec3& face) {
	std::uniform_real_distribution<float> scale_range(m_settings.min_scale, m_settings.max_scale);
	const float s = m_base_scale * scale_range(m_rng);
	const float yaw = std::atan2(face.x, face.z) + m_settings.yaw_offset;

	const glm::vec3 o = m_model->offset() * s;
	const glm::vec3 centre(base.x, k_ground_height + m_model->size().y * s / 2.f, base.z);

	engine::game_object_properties props;
	props.meshes = m_model->meshes();
	props.textures = m_model->textures();
	props.mesh_materials = m_model->mesh_materials();
	props.position = centre - transform_utils::rotate_offset_y(o, yaw) + o;
	props.scale = glm::vec3(s);
	props.rotation_axis = glm::vec3(0.f, 1.f, 0.f);
	props.rotation_amount = yaw;
	props.is_static = true;

	auto obj = engine::game_object::create(props);
	obj->set_offset(m_model->offset());
	m_objects.push_back(obj);
}

void roadside::render(const engine::ref<engine::shader>& shader) const {
	for (const auto& obj : m_objects)
		engine::renderer::submit(shader, obj);
}

engine::ref<roadside> roadside::create(const track& track, const roadside_settings& settings) {
	return std::make_shared<roadside>(track, settings);
}
