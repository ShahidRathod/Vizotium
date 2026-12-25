#pragma once

// ---------------------------------------------------------------------------
// Configuration macros.
// These MUST be defined before any GLM / GLFW header is included, otherwise
// the glm extensions and radians setting are silently ignored.
// ---------------------------------------------------------------------------
#define GLM_ENABLE_EXPERIMENTAL
#define GLM_FORCE_RADIANS
#define GLFW_INCLUDE_NONE

// ---------------------------------------------------------------------------
// Third-party headers.
// These are heavy and very rarely change, so they belong in the PCH.
// ---------------------------------------------------------------------------
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/projection.hpp>

// ---------------------------------------------------------------------------
// C++ standard library.
// Stable headers used by most translation units. Keeping them here removes
// repeated parsing cost from every .cpp.
// ---------------------------------------------------------------------------
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <numbers>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>



#include <glm/gtx/color_space.hpp>

// ---------------------------------------------------------------------------
// Project headers.
// Only put stable, widely used headers here. Frequently edited project
// headers stay out so editing them does not invalidate the whole PCH and
// force a full rebuild.
// ---------------------------------------------------------------------------
#include "debug.h"
#include "ShaderLoader.h"


enum class OptimizerType : int {
	Plain, Adam, Rms, AdaGrad, Momentum, COUNT
};

#define OptimizerTypeCase(optim) case (OptimizerType::optim) : return std::string(#optim);break;

inline std::string give_optimizer_string(OptimizerType type) {
	switch (type)
	{
		OptimizerTypeCase(Plain)
			OptimizerTypeCase(Adam)
			OptimizerTypeCase(Rms)
			OptimizerTypeCase(AdaGrad)
			OptimizerTypeCase(Momentum)

	default:
		break;
	}
	return "";
}

inline std::string give_optimizer_string(int t) {
	return give_optimizer_string(static_cast<OptimizerType>(t));
}

inline constexpr int no_optimizer_types() {
	return static_cast<int>(OptimizerType::COUNT);
}

