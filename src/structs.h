#pragma once

#include <GLFW/glfw3.h> // GLFWwindow
#include <cglm/types.h> // vec3
#include <stdbool.h>
#include <stddef.h> // offsetof
#include <stdint.h>
#include <vulkan/vulkan.h>

// Forward declaration: only a pointer is stored here, so the full Nuklear
// header isn't needed (including ui.h here would create an include cycle).
struct nk_context;


typedef struct {
  float center[3];
  float radius;
} Sphere;

typedef struct {
  int operationType;
  int arg1, arg2; // index in a SFD's array
  float k;
} BooleanOperation;


typedef struct {
  const char *applicationName;
  const char *engineName;
  const char *windowTitle;

  int windowWidth, windowHeight;
  bool fullscreen;

  uint32_t apiVersion;
  VkAllocationCallbacks *allocator;
  VkComponentMapping swapchainComponentsMapping;
  uint32_t swapchainBuffering;

  VkClearValue backgroundColor;

  float fov;
  float boundingRadius;

} Config;

typedef struct {
  VkImage *images;
  VkImageView *imageViews;
  VkDeviceMemory *memories;
  VkSampler sampler;
  struct nk_context *context;
} OverlayUI;
typedef struct {
  uint32_t imageCount;
  VkSwapchainKHR handle;
  VkImage *images;
  VkImageView *imageViews;
  VkFormat format;
  VkColorSpaceKHR colorSpace;
  VkExtent2D imageExtend;
  uint32_t imageAcquiredIndex;
} Swapchain;
typedef struct {
  GLFWwindow *handle;
  VkSurfaceKHR surface;
  Swapchain swapchain;
  OverlayUI ui;
} Window;
typedef struct {
  uint32_t queueFamily;
  VkInstance instance;
  VkPhysicalDevice physicalDevice;
  VkDevice device;
  VkQueue queue;

} Context;

// A host-visible, persistently mapped GPU buffer holding `objectCount` items
typedef struct {
  VkBuffer handle;
  VkDeviceMemory memory;
  void *mapped;
  uint32_t objectCount;
} BufferData;
typedef struct {
  VkPipeline computePipeline;
  VkPipelineLayout computePipelineLayout;
  VkCommandPool commandPool;
  VkCommandBuffer *commandBuffers;
  VkSemaphore imageAcquiredSemaphore;
  VkSemaphore *renderFinishedSemaphores;
  VkFence inFlightFence;

  VkDescriptorSetLayout descriptorSetLayout;
  VkDescriptorPool descriptorPool;
  VkDescriptorSet *descriptorSets; // jeden na obraz swapchaina

  BufferData sphereData;
  BufferData operationData;
} Renderer;

typedef struct {
  vec3 position;
  vec3 rotation;
  vec3 up;
} Player;


// Must match the push_constant block in raymarching.frag (std430: vec3 aligns
// to 16 bytes, so each vec3 that is followed by another vec3 needs padding)
typedef struct {
  vec3 playerPosition;  // offset 0
  float _pad0;          // offset 12
  vec3 playerRotation;  // offset 16 (radians: pitch, yaw, roll)
  float _pad1;          // offset 28
  vec3 cameraData;      // offset 32 (xy = resolution, z = fov in radians)
  float boundingRadius; // offset 44
  uint32_t sphereCount; // offset 48
  uint32_t operationCount; //offset 52
  float _pad2;
} PushConstants;

typedef struct {
  PushConstants pushConstants;
  BufferData sphereData;
  BufferData operationData;
  Sphere *spheres;
  uint32_t sphereCount;
  BooleanOperation *operations;
  uint32_t operationCount;
}Data;

_Static_assert(offsetof(PushConstants, playerRotation) == 16, "PC layout");
_Static_assert(offsetof(PushConstants, cameraData) == 32, "PC layout");
_Static_assert(offsetof(PushConstants, boundingRadius) == 44, "PC layout");
_Static_assert(offsetof(PushConstants, sphereCount) == 48, "PC layout");
_Static_assert(offsetof(PushConstants, operationCount) == 52, "PC layout");


typedef struct {
  Config config;
  Window window;
  Context context;
  Renderer renderer;
  Player player;
  Data data;
} State;

typedef struct {
  vec3 cellPosition;
  vec3 cellSize;
} RepetionOperation;

enum swapchainBuffering {
  SWAPCHAIN_DOUBLE_BUFFERING = 2,
  SWAPCHAIN_TRIPLE_BUFFERING = 3,
};

enum operationTypes {
  OPERATION_TYPE_UNION = 1,
  OPERATION_TYPE_INTERSECTION = 2,
  OPERATION_TYPE_DIFFERENCE = 3,
};
