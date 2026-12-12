#include <stdio.h>
#include "base_vk.h"

static short int
read_file(const char *f_name, uint32_t **buf, size_t *n)
{
    FILE *f;
    size_t sz;
    size_t readed_sz;

    fopen_s(&f, f_name, "rb");
    if (f == NULL)
        return -1;

    sz = 0;
    while (fgetc(f) != EOF)
        sz++;

    *n = sz;
    *buf = (uint32_t *)calloc(sz, sizeof(uint32_t));

    rewind(f);
    readed_sz = fread(*buf, 1, sz, f);

    fclose(f);

    return readed_sz == sz ? 0 : -1;
}

short int
run_base(BASE **vk_base, INFO *vk_info, HINSTANCE *mHdl, HWND *mWndHdl)
{
    uint32_t n;
    size_t shader_vert_sz;
    size_t shader_frag_sz;
    uint32_t *shader_vert;
    uint32_t *shader_frag;
    VkPhysicalDevice *devs;

    char *inst_ext[] = { "VK_KHR_surface", "VK_KHR_win32_surface" };
    char *dev_ext[] = { "VK_KHR_swapchain" };
    float q_priorities[] = { 1.0 };

    if (read_file("vert.spv", &shader_vert, &shader_vert_sz))
        return -1;

    if (read_file("frag.spv", &shader_frag, &shader_frag_sz))
        return -1;

    VkApplicationInfo app_inf =
    {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .apiVersion = vk_info -> api_ver
    };

    VkInstanceCreateInfo inst_inf =
    {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &app_inf,
        .enabledExtensionCount = 2,
        .ppEnabledExtensionNames = inst_ext
    };

    if (vkCreateInstance(&inst_inf, NULL, &((*vk_base) -> instance)))
        return -1;

    VkWin32SurfaceCreateInfoKHR surf_inf =
    {
        .sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR,
        .hinstance = *mHdl,
        .hwnd = *mWndHdl
    };

    if (vkCreateWin32SurfaceKHR((*vk_base) -> instance, &surf_inf, NULL, &((*vk_base) -> surface)))
        return -1;

    VkDeviceQueueCreateInfo queues_inf =
    {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = vk_info -> queue_family_n,
        .queueCount = 1,
        .pQueuePriorities = q_priorities
    };

    VkDeviceCreateInfo dev_inf =
    {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &queues_inf,
        .enabledExtensionCount = 1,
        .ppEnabledExtensionNames = dev_ext,
    };

    vkEnumeratePhysicalDevices((*vk_base) -> instance, &n, NULL);
    devs = (VkPhysicalDevice *)calloc((size_t)n, sizeof(VkPhysicalDevice));
    vkEnumeratePhysicalDevices((*vk_base) -> instance, &n, devs);

    (*vk_base) -> physical_dev = devs[vk_info -> physical_dev_n];

    if (vkCreateDevice((*vk_base) -> physical_dev, &dev_inf, NULL, &((*vk_base) -> device)))
        return -1;

    vkGetDeviceQueue((*vk_base) -> device, vk_info -> queue_family_n, 0, &((*vk_base) -> queue));

    VkSemaphoreCreateInfo sem_inf =
    {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO
    };

    if (vkCreateSemaphore((*vk_base) -> device, &sem_inf, NULL, &((*vk_base) -> in_semaphore)))
        return -1;

    if (vkCreateSemaphore((*vk_base) -> device, &sem_inf, NULL, &((*vk_base) -> out_semaphore)))
        return -1;

    VkShaderModuleCreateInfo shader_vert_inf =
    {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = shader_vert_sz,
        .pCode = shader_vert
    };

    if (vkCreateShaderModule((*vk_base) -> device, &shader_vert_inf, NULL, &((*vk_base) -> shader_vert)))
        return -1;

    VkShaderModuleCreateInfo shader_frag_inf =
    {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = shader_frag_sz,
        .pCode = shader_frag
    };

    if (vkCreateShaderModule((*vk_base) -> device, &shader_frag_inf, NULL, &((*vk_base) -> shader_frag)))
        return -1;

    /* Render Pass */

    VkAttachmentDescription attach_inf =
    {
        .format = vk_info -> images_format,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
        .stencilStoreOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        .finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
    };

    VkAttachmentReference attach_ref_inf =
    {
        .attachment = 0,
        .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
    };

    VkSubpassDescription subpass_inf =
    {
        .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
        .colorAttachmentCount = 1,
        .pColorAttachments = &attach_ref_inf
    };

    VkSubpassDependency depend_inf =
    {
        .srcSubpass = VK_SUBPASS_EXTERNAL,
        .dstSubpass = 0,
        .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        .srcAccessMask = 0,
        .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT
    };

    VkRenderPassCreateInfo pass_inf =
    {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
        .attachmentCount = 1,
        .pAttachments = &attach_inf,
        .subpassCount = 1,
        .pSubpasses = &subpass_inf,
        .dependencyCount = 1,
        .pDependencies = &depend_inf
    };

    if (vkCreateRenderPass((*vk_base) -> device, &pass_inf, NULL, &((*vk_base) -> render_pass)))
        return -1;

    free((void *)devs);
    free((void *)shader_vert);
    free((void *)shader_frag);
}
