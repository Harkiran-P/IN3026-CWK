#pragma once
#include <engine.h>
#include <random>
#include <string>
#include <vector>
#include "roadside.h" 

class track;

class village
{
public:
	village(const track& road, const std::vector<avoid_circle>& avoid);
	void render(const engine::ref<engine::shader>& shader) const;
	const std::vector<glm::vec3>& lamps() const { return m_lamps; }
	static engine::ref<village> create(const track& road, const std::vector<avoid_circle>& avoid);

private:
	void build_gate(const track& road);
	void build_side(const track& road, float side);
	void build_gap(const track& road, float distance, float side);

	// True if a circle on the ground is clear of the road, the mountains and the terrain edge
	bool is_free(const track& road, const glm::vec3& centre, float radius) const;

	// Stands a model on the ground with its front turned to face the given direction
	void place(const engine::ref<engine::model>& model, const glm::vec3& position, const glm::vec3& face, float scale);

	float random(float min, float max);

	std::vector<avoid_circle> m_avoid; // mountains, plus each house as it is placed
	std::mt19937 m_rng;

	engine::ref<engine::model> m_gate;
	engine::ref<engine::model> m_house;
	engine::ref<engine::model> m_tree;
	engine::ref<engine::model> m_fence;
	std::vector<engine::ref<engine::model>> m_props;

	std::vector<engine::ref<engine::game_object>> m_objects;
	std::vector<glm::vec3> m_lamps;
};
