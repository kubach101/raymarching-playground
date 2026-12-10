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

  VkDescriptorPool descriptorPool;
  VkDescriptorSetLayout perImagelayout;
  VkDescriptorSet *perImageSets;

  VkDescriptorSetLayout singleLayout;
  VkDescriptorSet singleSet;
}DescriptorSets;
typedef struct {
  VkPipeline computePipeline;
  VkPipelineLayout computePipelineLayout;
  VkCommandPool commandPool;
  VkCommandBuffer *commandBuffers;
  VkSemaphore imageAcquiredSemaphore;
  VkSemaphore *renderFinishedSemaphores;
  VkFence inFlightFence;

  DescriptorSets descriptor;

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
  uint32_t objectCount;
  float _pad2, _pad3;
} PushConstants;

// Must match Object in raymarching.comp (std430: the struct is 16-byte
// aligned, so each element is 56 bytes of data rounded up to 64)
typedef struct {
  vec4 xyzr;     // offset 0  (pos, sphere radius)
  vec4 qrot;     // offset 16 (rotation quaternion, cglm versor: w last)
  vec4 dimk;     // offset 32 (cube size in xyz)
  float k;       // offset 48 (smoothing)
  uint32_t type; // offset 52
  float _pad0, _pad1; // -> 64
}Object;

_Static_assert(offsetof(Object, dimk) == 32, "Object layout");
_Static_assert(offsetof(Object, k) == 48, "Object layout");
_Static_assert(offsetof(Object, type) == 52, "Object layout");
_Static_assert(sizeof(Object) == 64, "Object layout");

typedef struct {
  PushConstants pushConstants;
  BufferData objBuffer;
  Object *objects;
}Data;

typedef struct {
  Config config;
  Window window;
  Context context;
  Renderer renderer;
  Player player;
  Data data;
} State;

enum swapchainBuffering {
  SWAPCHAIN_DOUBLE_BUFFERING = 2,
  SWAPCHAIN_TRIPLE_BUFFERING = 3,
};

enum operationTypes {
    SPHERE = 0,
    CUBE = 1,
    UNION = 2,
   INTERSECTION = 3,
  DIFFERENCE = 4,
};

enum DescriptorSetCount {
    LAYOUT_CONSTANT = 1,
    LAYOUT_PER_IMAGE = 2,
};
