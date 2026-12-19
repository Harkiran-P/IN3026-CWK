#pragma once
#include <engine.h>

class track;

// Finite state machine for the kaiju chaser
enum class kaiju_state { asleep, waking, chasing, blocked };

class kaiju
{
public:
	kaiju(const track& road);
	void on_update(float dt, const track& road, float car_distance);
	void reset(const track& road);
	bool has_caught() const { return m_caught; }
	kaiju_state state() const { return m_state; }
	const engine::ref<engine::game_object>& object() const { return m_object; }
	static engine::ref<kaiju> create(const track& road);

private:
	void place(const track& road);
	void play(uint32_t clip);

	engine::ref<engine::game_object> m_object;
	kaiju_state m_state = kaiju_state::asleep;
	float m_distance;       
	float m_timer = 0.f;       
	bool m_caught = false;
	engine::ref<engine::skinned_mesh> m_mesh;  
	uint32_t m_clip = 0xFFFFFFFFu;        
	float m_scale = 1.f;
};
