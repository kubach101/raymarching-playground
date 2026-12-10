#pragma once

#include "structs.h"
#include "utils.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h> // memcpy
#include <vulkan/vulkan.h>

void createStorageBuffer(State *state, BufferData *buffer, const void *data,
                         size_t objectSize, uint32_t objectCount) {
  buffer->objectCount = objectCount;
  VkDeviceSize size = (VkDeviceSize)objectSize * objectCount;

  PANIC_IF(vkCreateBuffer(state->context.device,
                          &(VkBufferCreateInfo){
                              .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
                              .size = size,
                              .usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                              .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
                          },
                          state->config.allocator, &buffer->handle),
           "Couldn't create a buffer\n");

  VkMemoryRequirements memoryRequirements;
  vkGetBufferMemoryRequirements(state->context.device, buffer->handle,
                                &memoryRequirements);

  VkPhysicalDeviceMemoryProperties physicalDeviceMemoryProperties;
  vkGetPhysicalDeviceMemoryProperties(state->context.physicalDevice,
                                      &physicalDeviceMemoryProperties);

  uint32_t memoryPropertiesIndex = getMemoryPropertiesIndex(
      &physicalDeviceMemoryProperties, memoryRequirements,
      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
          VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

  PANIC_IF(vkAllocateMemory(state->context.device,
                            &(VkMemoryAllocateInfo){
                                .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
                                .memoryTypeIndex = memoryPropertiesIndex,
                                .allocationSize = memoryRequirements.size},
                            state->config.allocator, &buffer->memory),
           "Couldn't allocate memory\n");

  PANIC_IF(vkBindBufferMemory(state->context.device, buffer->handle,
                              buffer->memory, 0),
           "Couldn't bind buffer\n");
  PANIC_IF(
      vkMapMemory(state->context.device, buffer->memory, 0, VK_WHOLE_SIZE,
                       0, &buffer->mapped),
           "Couldn't map memory\n");

  memcpy(buffer->mapped, data, (size_t)size);
}
void destroyStorageBuffer(State *state, BufferData *buffer) {
  // Reverse of create: unmap -> destroy buffer -> free the memory behind it
  vkUnmapMemory(state->context.device, buffer->memory);
  vkDestroyBuffer(state->context.device, buffer->handle,
                  state->config.allocator);
  vkFreeMemory(state->context.device, buffer->memory, state->config.allocator);
}
void createObjectBuffer(State *state) {
    createStorageBuffer(state, &state->data.objBuffer, state->data.objects, sizeof(Object), state->data.objBuffer.objectCount);
}
void destroyObjectBuffer(State *state) {
    destroyStorageBuffer(state, &state->data.objBuffer);
}
