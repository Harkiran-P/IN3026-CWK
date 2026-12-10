#pragma once
#include <glm/glm.hpp>
#include <cmath>

namespace transform_utils
{
	// converts an angle (radians) to a forward vector
	// heading of 0 faces down the negative x axis to match the car models defaul orientation
	inline glm::vec3 heading_to_forward(float heading)
	{
		return glm::vec3(-std::cos(heading), 0.f, std::sin(heading));
	}

	// rotates an offset vector around the y axis by the given yaw angle (radians)
	inline glm::vec3 rotate_offset_y(const glm::vec3& offset, float yaw) {
		const float c = std::cos(yaw);
		const float s = std::sin(yaw);
		return glm::vec3(c * offset.x + s * offset.z, offset.y, -s * offset.x + c * offset.z);
	}

}
