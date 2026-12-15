#pragma once
#include <engine.h>

class car;

// Rear-view mirror: a second camera looking back from the car,
class rear_mirror
{
public:
	rear_mirror();

	void on_update(const car& target);

	void begin() const;
	void end() const;

	engine::perspective_camera& camera() { return m_camera; }

private:
	engine::perspective_camera m_camera;
};
