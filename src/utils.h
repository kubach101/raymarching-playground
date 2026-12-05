#pragma once

#include <GLFW/glfw3.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h> // malloc, exit, atexit, _get_pgmptr
#include <string.h> // strrchr
#include <vulkan/vulkan.h>

#ifdef __linux__
#include <unistd.h> // readlink
#endif

#define PANIC_IF(ERROR, FORMAT, ...)                                           \
  do {                                                                         \
    int panic_err_ = (ERROR);                                                  \
    if (panic_err_) {                                                          \
      fprintf(stderr,                                                          \
              "\033[1;31m%s -> %s -> %i -> Error(%i): " FORMAT "\033[0m\n",    \
              __FILE__, __func__, __LINE__, panic_err_, ##__VA_ARGS__);        \
      exit(1);                                                                 \
    }                                                                          \
  } while (0)

#define ARRAY_COUNT(arr) (sizeof(arr) / sizeof((arr)[0]))

// Reads a whole binary file (e.g. SPIR-V). Caller frees the returned buffer.
uint32_t *readSpirvFile(const char *path, size_t *outSize) {
  FILE *file = fopen(path, "rb");
  PANIC_IF(!file, "Couldn't open file: %s\n", path);
  fseek(file, 0, SEEK_END);
  long size = ftell(file);
  fseek(file, 0, SEEK_SET);
  PANIC_IF(size <= 0 || size % 4 != 0, "Invalid SPIR-V file: %s\n", path);

  uint32_t *code = malloc((size_t)size);
  PANIC_IF(!code, "Couldn't allocate memory for file: %s\n", path);
  PANIC_IF(fread(code, 1, (size_t)size, file) != (size_t)size,
           "Couldn't read file: %s\n", path);
  fclose(file);

  *outSize = (size_t)size;
  return code;
}

// Writes the directory containing the running executable (with a trailing
// separator) into `out`. Writes "" if it can't be determined.
static void getExeDir(char *out, size_t cap) {
  out[0] = '\0';
#ifdef _WIN32
  char *exePath = NULL;
  if (_get_pgmptr(&exePath) != 0 || !exePath)
    return;
  snprintf(out, cap, "%s", exePath);
#elif defined(__linux__)
  ssize_t len = readlink("/proc/self/exe", out, cap - 1);
  if (len <= 0) {
    out[0] = '\0';
    return;
  }
  out[len] = '\0';
#endif
  // Strip the file name, keep the trailing slash.
  char *slash = strrchr(out, '/');
  char *backslash = strrchr(out, '\\');
  if (backslash > slash)
    slash = backslash;
  if (slash)
    slash[1] = '\0';
  else
    out[0] = '\0';
}

// Loads a SPIR-V shader by file name. Looks next to the executable first
// (so a shipped exe + .spv pair works), then falls back to the build's
// shader directory (SHADER_DIR).
uint32_t *readShader(const char *name, size_t *outSize) {
  char dir[4096], path[4096 + 256];
  getExeDir(dir, sizeof(dir));
  snprintf(path, sizeof(path), "%s%s", dir, name);

  FILE *probe = fopen(path, "rb");
  if (probe) {
    fclose(probe);
    return readSpirvFile(path, outSize);
  }

  snprintf(path, sizeof(path), "%s%s", SHADER_DIR, name);
  return readSpirvFile(path, outSize);
}

uint32_t clamp(uint32_t val, uint32_t min, uint32_t max) {
  if (val < min)
    return min;
  else if (val > max)
    return max;
  else
    return val;
}

void logInfo() {
  uint32_t instanceApiVersion;
  PANIC_IF(vkEnumerateInstanceVersion(&instanceApiVersion),
           "Couldn't enumerate VkInstance\n");
  uint32_t apiVersionVariant = VK_API_VERSION_VARIANT(instanceApiVersion);
  uint32_t apiVersionMajor = VK_API_VERSION_MAJOR(instanceApiVersion);
  uint32_t apiVersionMinor = VK_API_VERSION_MINOR(instanceApiVersion);
  uint32_t apiVersionPatch = VK_API_VERSION_PATCH(instanceApiVersion);
  printf("Vulkan API: %i.%i.%i.%i\n", apiVersionVariant, apiVersionMajor,
         apiVersionMinor, apiVersionPatch);
  printf("GLFW: %s\n", glfwGetVersionString());
}

void glfwErrorCallback(int error, const char *description) {
  PANIC_IF(error, "GLFW Error: %s\n", description);
}
void exitCallback() { glfwTerminate(); }
void setupErrorHandeling() {
  glfwSetErrorCallback(glfwErrorCallback);
  atexit(exitCallback);
}

// Returns the index of a memory type that the resource allows (memoryTypeBits)
// and that has all of `wantedFlags`, e.g. HOST_VISIBLE for CPU-written
// buffers or DEVICE_LOCAL for GPU-only images.
uint32_t getMemoryPropertiesIndex(
    const VkPhysicalDeviceMemoryProperties *memoryProperties,
    VkMemoryRequirements memoryRequirements,
    VkMemoryPropertyFlags wantedFlags) {
  uint32_t memoryPropertiesIndex = UINT32_MAX;
  for (uint32_t i = 0; i < memoryProperties->memoryTypeCount; i++) {
    bool allowedByBuffer = (memoryRequirements.memoryTypeBits & (1u << i)) != 0;
    bool hasWantedFlags = (memoryProperties->memoryTypes[i].propertyFlags &
                           wantedFlags) == wantedFlags;

    if (allowedByBuffer && hasWantedFlags) {
      memoryPropertiesIndex = i;
      break;
    }
  }
  PANIC_IF(memoryPropertiesIndex == UINT32_MAX,
           "Memory doesn't have properties needed\n");

  return memoryPropertiesIndex;
}
