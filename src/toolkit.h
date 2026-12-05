#pragma once

// Nuklear's implementation must be compiled exactly once, so these defines
// have to be set before the FIRST include of ui.h anywhere -- keep this at
// the top, before application.h (which also includes ui.h).
#define NK_IMPLEMENTATION
#define NK_GLFW_VULKAN_IMPLEMENTATION

#include "application.h"
