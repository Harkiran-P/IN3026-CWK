#pragma once
#include <glm/glm.hpp>
#include <cmath>

namespace transform_utils
{
	inline glm::vec3 heading_to_forward(float heading)
	{
		return glm::vec3(-std::cos(heading), 0.f, std::sin(heading));
	}

	inline glm::vec3 rotate_offset_y(const glm::vec3& offset, float yaw) {
		const float c = std::cos(yaw);
		const float s = std::sin(yaw);
		return glm::vec3(c * offset.x + s * offset.z, offset.y, -s * offset.x + c * offset.z);
	}

}
