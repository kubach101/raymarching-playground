#pragma once

#include "structs.h"
#include "utils.h"
#include <GLFW/glfw3.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <vulkan/vulkan.h>

void acquireSwapchainImage(State *state) {
  PANIC_IF(vkAcquireNextImageKHR(state->context.device,
                                 state->window.swapchain.handle, UINT64_MAX,
                                 state->renderer.imageAcquiredSemaphore, NULL,
                                 &state->window.swapchain.imageAcquiredIndex),
           "Couldn't acquire next image\n");
}

void presentSwapchainImage(State *state) {
  PANIC_IF(vkQueuePresentKHR(
               state->context.queue,
               &(VkPresentInfoKHR){
                   .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
                   .swapchainCount = 1,
                   .pSwapchains = &state->window.swapchain.handle,
                   .pImageIndices = &state->window.swapchain.imageAcquiredIndex,
                   .waitSemaphoreCount = 1,
                   .pWaitSemaphores =
                       &state->renderer.renderFinishedSemaphores
                            [state->window.swapchain.imageAcquiredIndex],
               }),
           "Couldn't present swapchain image\n");

  PANIC_IF(vkWaitForFences(state->context.device, 1,
                           &state->renderer.inFlightFence, true, UINT64_MAX),
           "Couldn't wait for fence\n");
  PANIC_IF(
      vkResetFences(state->context.device, 1, &state->renderer.inFlightFence),
      "Couldn't reset the fence\n");
}

void createSurface(State *state) {
  PANIC_IF(
      glfwCreateWindowSurface(state->context.instance, state->window.handle,
                              state->config.allocator, &state->window.surface),
      "Couldn't create GLFW surface\n");
}
void destroySurface(State *state) {
  vkDestroySurfaceKHR(state->context.instance, state->window.surface,
                      state->config.allocator);
}

VkSurfaceCapabilitiesKHR getSurfaceCapabilities(const State *state) {
  VkSurfaceCapabilitiesKHR surfaceCapabilities;
  PANIC_IF(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
               state->context.physicalDevice, state->window.surface,
               &surfaceCapabilities),
           "Couldn't get surface capabilities\n");
  return surfaceCapabilities;
}
VkSurfaceFormatKHR selectSurfaceFormat(State *state) {
  uint32_t surfaceFormatCount;
  PANIC_IF(vkGetPhysicalDeviceSurfaceFormatsKHR(state->context.physicalDevice,
                                                state->window.surface,
                                                &surfaceFormatCount, NULL),
           "Couldn't get physical device surface format count\n");
  printf("Number of surface formats detected: %i\n", surfaceFormatCount);

  VkSurfaceFormatKHR *surfaceFormats =
      malloc(surfaceFormatCount * sizeof(VkSurfaceFormatKHR));
  PANIC_IF(!surfaceFormats, "Couldn't allocate surface format array");
  PANIC_IF(vkGetPhysicalDeviceSurfaceFormatsKHR(
               state->context.physicalDevice, state->window.surface,
               &surfaceFormatCount, surfaceFormats),
           "Couldn't get physical device surface formats\n");

  uint32_t surfaceFormatIndex = UINT32_MAX;
  for (int i = 0; i < surfaceFormatCount; i++) {
    if (surfaceFormats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR &&
        surfaceFormats[i].format == VK_FORMAT_B8G8R8A8_UNORM) {
      surfaceFormatIndex = i;
      break;
    }
  }
  PANIC_IF(surfaceFormatIndex == UINT32_MAX,
           "Couldn't fint suitable surface format\n");
  VkSurfaceFormatKHR surfaceFormat = surfaceFormats[surfaceFormatIndex];

  VkFormatProperties formatProperties;
  vkGetPhysicalDeviceFormatProperties(state->context.physicalDevice,
                                      surfaceFormat.format, &formatProperties);

  PANIC_IF(!(formatProperties.optimalTilingFeatures &
             VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT),
           "Swapchain format doesn't support storage images\n");

  free(surfaceFormats);
  return surfaceFormat;
}
VkPresentModeKHR getPresentMode(State *state) {

  uint32_t presentModeCount;
  PANIC_IF(vkGetPhysicalDeviceSurfacePresentModesKHR(
               state->context.physicalDevice, state->window.surface,
               &presentModeCount, NULL),
           "Couldn't get physical device present mode count\n");
  printf("Number of present modes detected: %i\n", presentModeCount);
  VkPresentModeKHR *presentModes =
      malloc(presentModeCount * sizeof(VkPresentModeKHR));
  PANIC_IF(!presentModes, "Couldn't allocate present modes array\n");
  PANIC_IF(vkGetPhysicalDeviceSurfacePresentModesKHR(
               state->context.physicalDevice, state->window.surface,
               &presentModeCount, presentModes),
           "Couldn't get physical device present modes\n");

  uint32_t presentModeIndex = UINT32_MAX;
  for (int i = 0; i < presentModeCount; i++) {
    if (presentModes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
      presentModeIndex = i;

      break;
    }
  }
  VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;
  if (presentModeIndex != UINT32_MAX) {
    presentMode = presentModes[presentModeIndex];
    printf("Selected present mode: MAILBOX\n");
  } else {
    printf("Selected present mode: FIFO\n");
  }
  free(presentModes);
  return presentMode;
}

void getSwapchainImages(State *state) {
  PANIC_IF(vkGetSwapchainImagesKHR(state->context.device,
                                   state->window.swapchain.handle,
                                   &state->window.swapchain.imageCount, NULL),
           "Couldn't get swapchain images count\n");
  printf("Number of swapchain images detected: %i\n",
         state->window.swapchain.imageCount);
  state->window.swapchain.images =
      malloc(state->window.swapchain.imageCount * sizeof(VkImage));
  PANIC_IF(!state->window.swapchain.images,
           "Couldn't allocate swapchain image array");
  PANIC_IF(vkGetSwapchainImagesKHR(state->context.device,
                                   state->window.swapchain.handle,
                                   &state->window.swapchain.imageCount,
                                   state->window.swapchain.images),
           "Couldn't get swapchain images\n");
}
void createSwapchainImageViews(State *state) {
  state->window.swapchain.imageViews =
      malloc(state->window.swapchain.imageCount * sizeof(VkImageView));
  PANIC_IF(!state->window.swapchain.imageViews,
           "Couldn't allocate swapchain image views array");

  for (int i = 0; i < state->window.swapchain.imageCount; i++) {
    PANIC_IF(
        vkCreateImageView(
            state->context.device,
            &(VkImageViewCreateInfo){
                .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                .format = state->window.swapchain.format,
                .image = state->window.swapchain.images[i],
                .components = state->config.swapchainComponentsMapping,
                
                .subresourceRange =
                    (VkImageSubresourceRange){.aspectMask =
                                                  VK_IMAGE_ASPECT_COLOR_BIT,
                                              .layerCount = 1,
                                              .levelCount = 1},
                .viewType = VK_IMAGE_VIEW_TYPE_2D,
            },
            state->config.allocator, &state->window.swapchain.imageViews[i]),
        "Couldn't create image view\n");
  }
}
void createSwapchain(State *state) {
  VkSurfaceCapabilitiesKHR surfaceCapabilities = getSurfaceCapabilities(state);
  VkSurfaceFormatKHR surfaceFormat = selectSurfaceFormat(state);
  VkPresentModeKHR presentMode = getPresentMode(state);

  state->window.swapchain.format = surfaceFormat.format;
  state->window.swapchain.colorSpace = surfaceFormat.colorSpace;
    VkExtent2D extent = surfaceCapabilities.currentExtent;
    if (extent.width == UINT32_MAX) {
        int w, h;
        glfwGetFramebufferSize(state->window.handle, &w, &h);
        extent.width  = clamp((uint32_t)w, surfaceCapabilities.minImageExtent.width,  surfaceCapabilities.maxImageExtent.width);
        extent.height = clamp((uint32_t)h, surfaceCapabilities.minImageExtent.height, surfaceCapabilities.maxImageExtent.height);
    }state->window.swapchain.imageExtend = extent;


  PANIC_IF(
      !(surfaceCapabilities.supportedUsageFlags & VK_IMAGE_USAGE_STORAGE_BIT),
      "Surface doesn't support storage usage\n");

  PANIC_IF(
      vkCreateSwapchainKHR(
          state->context.device,
          &(VkSwapchainCreateInfoKHR){
              .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
              .surface = state->window.surface,
              .queueFamilyIndexCount = 1,
              .pQueueFamilyIndices = &state->context.queueFamily,
              .clipped = true,
              .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
              .imageArrayLayers = 1,
              .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
              .imageUsage = VK_IMAGE_USAGE_STORAGE_BIT,
              .oldSwapchain =
                  state->window.swapchain
                      .handle, // no old swapchain so it is equal to NULL
              .preTransform = surfaceCapabilities.currentTransform,
              .imageExtent = state->window.swapchain.imageExtend,
              .imageFormat = state->window.swapchain.format,
              .presentMode = presentMode,
              .minImageCount = clamp(state->config.swapchainBuffering,
                                     surfaceCapabilities.minImageCount,
                                     surfaceCapabilities.maxImageCount
                                         ? surfaceCapabilities.maxImageCount
                                         : UINT32_MAX),
          },
          state->config.allocator, &state->window.swapchain.handle),
      "Couldn't create swapchain\n");
  getSwapchainImages(state);
  createSwapchainImageViews(state);
}
void destroySwapchain(State *state) {
  for (int i = 0; i < state->window.swapchain.imageCount; i++) {
    vkDestroyImageView(state->context.device,
                       state->window.swapchain.imageViews[i],
                       state->config.allocator);
  }
  free(state->window.swapchain.imageViews);
  free(state->window.swapchain.images);

  vkDestroySwapchainKHR(state->context.device, state->window.swapchain.handle,
                        state->config.allocator);
}
void createWindow(State *state) {
  glfwInit();
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

  int windowWidth = state->config.windowWidth;
  int windowHeight = state->config.windowHeight;
  GLFWmonitor *windowMonitor = NULL;
  if (state->config.fullscreen) {
    windowMonitor = glfwGetPrimaryMonitor();
    const GLFWvidmode *mode = glfwGetVideoMode(windowMonitor);
    windowWidth = mode->width;
    windowHeight = mode->height;
  }
  state->window.handle =
      glfwCreateWindow(windowWidth, windowHeight, state->config.windowTitle,
                       windowMonitor, NULL);
  createSurface(state);
  createSwapchain(state);
}
void destroyWindow(State *state) {
  destroySwapchain(state);
  destroySurface(state);
  glfwDestroyWindow(state->window.handle);
  state->window.handle = NULL;
}
