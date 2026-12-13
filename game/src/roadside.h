#pragma once
#include <engine.h>
#include <vector>
#include <random>
#include <string>

class track;

struct avoid_circle {
	glm::vec3 centre;
	float radius;
};

struct roadside_settings {
	std::string model_path;
	int count = 10;
	float height = 2.2f;
	float min_scale = 0.8f;
	float max_scale = 1.3f;
	float margin = 2.5f;
	float yaw_offset = 0.f;
	unsigned int seed = 7;
	float spread = 0.f;
	bool forest_only = false;
	std::vector<avoid_circle> avoid;
};

class roadside
{
public:
	roadside(const track& track, const roadside_settings& settings);
	void spawn(const track& track, int count);
	void render(const engine::ref<engine::shader>& shader) const;
	const std::vector<engine::ref<engine::game_object>>& objects() const { return m_objects; }
	static engine::ref<roadside> create(const track& track, const roadside_settings& settings);

private:
	void spawn_one(const track& track);
	void place_object(const glm::vec3& base, const glm::vec3& face);

	roadside_settings m_settings;
	std::mt19937 m_rng;
	engine::ref<engine::model> m_model;
	float m_base_scale = 1.f;
	std::vector<engine::ref<engine::game_object>> m_objects;
};
