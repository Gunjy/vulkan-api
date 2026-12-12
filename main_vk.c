#include "main_vk.h"
#include "general_vk.h"
#include "setup_vk.h"
#include "base_vk.h"
#include "view_vk.h"

INFO *vk_info;
BASE *vk_base;
VIEW *vk_view;

short int
run_vk(HINSTANCE *mHdl, HWND *mWndHdl)
{
    vk_info = (INFO *)malloc(sizeof(INFO));
    vk_base = (BASE *)malloc(sizeof(BASE));
    vk_view = (VIEW *)malloc(sizeof(VIEW));

    vk_view -> img_views = (VkImageView *)calloc((size_t)vk_info -> images_n, sizeof(VkImageView));
    vk_view -> imgs = (VkImage *)calloc((size_t)vk_info -> images_n, sizeof(VkImage));
    vk_view -> frame_bufs = (VkFramebuffer *)calloc((size_t)vk_info -> images_n, sizeof(VkFramebuffer));
    vk_view -> command_bufs = (VkCommandBuffer *)calloc((size_t)vk_info -> images_n, sizeof(VkCommandBuffer));

    if (get_info(&vk_info, mHdl, mWndHdl))
        return -1;

    if (run_base(&vk_base, vk_info, mHdl, mWndHdl))
        return -1;

    if (run_view(&vk_view, vk_base, vk_info))
        return -1;

    return 0;
}

void
stop_vk(void)
{
    vkDeviceWaitIdle(vk_base -> device);

    for (unsigned int i = 0; i < vk_info -> images_n; i++)
    {
        vkDestroyFramebuffer(vk_base ->device, vk_view -> frame_bufs[i], NULL);
        vkDestroyImageView(vk_base -> device, vk_view -> img_views[i], NULL);
    }

    vkFreeCommandBuffers(vk_base -> device, vk_view -> pool, vk_info -> images_n, vk_view -> command_bufs);
    vkDestroyCommandPool(vk_base -> device, vk_view -> pool, NULL);
    vkDestroyPipelineLayout(vk_base -> device, vk_view -> layout, NULL);
    vkDestroyPipeline(vk_base -> device, vk_view -> pipeline, NULL);
    vkDestroySwapchainKHR(vk_base -> device, vk_view -> chain, NULL);

    vkDestroyRenderPass(vk_base -> device, vk_base -> render_pass, NULL);
    vkDestroyShaderModule(vk_base -> device, vk_base -> shader_vert, NULL);
    vkDestroyShaderModule(vk_base -> device, vk_base -> shader_frag, NULL);
    vkDestroySemaphore(vk_base -> device, vk_base -> in_semaphore, NULL);
    vkDestroySemaphore(vk_base -> device, vk_base -> out_semaphore, NULL);
    vkDestroyDevice(vk_base -> device, NULL);
    vkDestroySurfaceKHR(vk_base -> instance, vk_base -> surface, NULL);
    vkDestroyInstance(vk_base -> instance, NULL);

    free((void *)vk_view -> imgs);
    free((void *)vk_view -> img_views);
    free((void *)vk_view -> frame_bufs);
    free((void *)vk_view -> command_bufs);

    free((void *)vk_info);
    free((void *)vk_base);
    free((void *)vk_view);
}

short int
review_vk(void)
{
    vkDeviceWaitIdle(vk_base -> device);

    for (unsigned int i = 0; i < vk_info -> images_n; i++)
    {
        vkDestroyFramebuffer(vk_base ->device, vk_view -> frame_bufs[i], NULL);
        vkDestroyImageView(vk_base -> device, vk_view -> img_views[i], NULL);
    }

    vkFreeCommandBuffers(vk_base -> device, vk_view -> pool, vk_info -> images_n, vk_view -> command_bufs);
    vkDestroyCommandPool(vk_base -> device, vk_view -> pool, NULL);
    vkDestroyPipelineLayout(vk_base -> device, vk_view -> layout, NULL);
    vkDestroyPipeline(vk_base -> device, vk_view -> pipeline, NULL);
    vkDestroySwapchainKHR(vk_base -> device, vk_view -> chain, NULL);

    if (run_view(&vk_view, vk_base, vk_info))
        return -1;

    return 0;
}

int
render_view(void)
{
    int res;
    uint32_t image_num;
    const VkPipelineStageFlags flags = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

    res = (int)vkAcquireNextImageKHR(vk_base -> device, vk_view -> chain, UINT64_MAX, \
                                     vk_base -> in_semaphore, VK_NULL_HANDLE, &image_num);

    if (res)
        return res;

    VkSubmitInfo submit_inf =
    {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &(vk_base -> in_semaphore),
        .pWaitDstStageMask = &flags,
        .commandBufferCount = 1,
        .pCommandBuffers = vk_view -> command_bufs + image_num,
        .signalSemaphoreCount = 1,
        .pSignalSemaphores = &(vk_base -> out_semaphore)
    };

    res = vkQueueSubmit(vk_base -> queue, 1, &submit_inf, VK_NULL_HANDLE);

    if (res)
        return res;

    VkPresentInfoKHR pres_inf =
    {
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &(vk_base -> out_semaphore),
        .swapchainCount = 1,
        .pSwapchains = &(vk_view -> chain),
        .pImageIndices = &image_num
    };

    res = vkQueuePresentKHR(vk_base -> queue, &pres_inf);

    if (res)
        return res;

    return 0;
}
