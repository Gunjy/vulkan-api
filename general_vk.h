#pragma once
#include "windows.h"
#include "vulkan.h"
#include "vulkan_win32.h"

#if defined LOG || defined DEBUG
#include <stdio.h>
#define FILENAME "log.txt"
#endif

typedef struct _info
{
    uint32_t api_ver;
    unsigned short int physical_dev_n;
    unsigned short int queue_family_n;
    unsigned short int images_n;
    VkFormat images_format;
} INFO;

typedef struct _base
{
    VkInstance instance;
    VkSurfaceKHR surface;
    VkPhysicalDevice physical_dev;
    VkDevice device;
    VkQueue queue;
    VkSemaphore in_semaphore;
    VkSemaphore out_semaphore;
    VkShaderModule shader_vert;
    VkShaderModule shader_frag;
    VkRenderPass render_pass;
} BASE;

typedef struct _view
{
    VkSwapchainKHR chain;
    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkImage *imgs;
    VkImageView *img_views;
    VkFramebuffer *frame_bufs;
    VkCommandPool pool;
    VkCommandBuffer *command_bufs;
} VIEW;
