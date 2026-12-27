#include "structs.h"
#include "toolkit.h"
#include <stdbool.h>
#include <stdlib.h> // EXIT_SUCCESS
#include <vulkan/vulkan.h>

int main(void) {

    Object objects[] = {
        {
            .type =BOX,
            .xyzr = {0.0f, 0.0f, 0.0f, 0.2f},
            .dimk = {1.0f, 1.0f, 1.0f},
            .qrot = {0.57735f, 0.57735f, 0.57735f, 0.0f}, // must be unit length
            .color = {1.0f, 0.0f, 0.0f},
        },
        {
            .type = SPHERE,
            .xyzr = {0.0f, 0.0f, 0.0f, 0.6f},
            .color = {0.0f, 1.0f, 0.0f},
        },
        {
        .type = DIFFERENCE,
        },
        {
            .type = CYLINDER,
            .xyzr = {1.0f, 0.0f, 2.0f, 0.0f},
            .dimk = {1.0f, 1.5f, 1.0f, 1.0f},
.qrot = {0.408248f, 0.408248f, 0.408248f, 0.707107f},
            .color = {0.0f, 0.0f, 1.0f},
        },
        {
        .type = UNION,}
    };

  State state ={
      .config =
          {
              .windowTitle = "raymarching playground",
              .windowWidth = 1200,
              .windowHeight = 800,
              .fullscreen = false,
              .apiVersion = VK_API_VERSION_1_3,
              .applicationName = "raymarching playground",
              .engineName = "ray spark",
              .swapchainComponentsMapping = (VkComponentMapping){},
              .swapchainBuffering = SWAPCHAIN_TRIPLE_BUFFERING,
              .backgroundColor = {{0.03f, 0.03f, 0.03f, 1.0f}},
              .fov = 45.0f,
              .boundingRadius = 160.0f,
          },
      .player = {.position = {0.0f, 0.0f, -4.0f}},
      .data = {
      .objects = objects,
      .objBuffer={
      .objectCount = ARRAY_COUNT(objects),}}
  };

  init(&state);
  loop(&state);
  cleanup(&state);

  return EXIT_SUCCESS;
}
