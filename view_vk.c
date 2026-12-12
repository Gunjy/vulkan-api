#include "view_vk.h"

short int
run_view(VIEW **vk_view, BASE *vk_base, INFO *vk_info)
{
    VkSurfaceCapabilitiesKHR surf_cap;

    if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vk_base -> physical_dev, vk_base -> surface, &surf_cap))
        return -1;

    VkExtent2D surf_extent = { surf_cap.currentExtent.width, surf_cap.currentExtent.height };

    VkSwapchainCreateInfoKHR chain_inf =
    {
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface = vk_base -> surface,
        .minImageCount = vk_info -> images_n,
        .imageFormat = vk_info -> images_format,
        .imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,
        .imageExtent = surf_extent,
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = vk_info -> queue_family_n,
        .preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
        .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode = VK_PRESENT_MODE_FIFO_KHR,
        .clipped = VK_TRUE,
        .oldSwapchain = VK_NULL_HANDLE
    };
    
    if (vkCreateSwapchainKHR(vk_base -> device, &chain_inf, NULL, &((*vk_view) -> chain)))
        return -1;

    /* Graphics Pipeline */

    VkPipelineShaderStageCreateInfo vert_stage_inf =
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage = VK_SHADER_STAGE_VERTEX_BIT,
        .module = vk_base -> shader_vert,
        .pName = "main"
    };

    VkPipelineShaderStageCreateInfo frag_stage_inf =
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
        .module = vk_base -> shader_frag,
        .pName = "main"
    };

    VkPipelineShaderStageCreateInfo shader_stages_infos[] = { vert_stage_inf, frag_stage_inf };

    VkPipelineVertexInputStateCreateInfo vertex_input_inf =
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount = 0,
        .vertexAttributeDescriptionCount = 0
    };

    VkPipelineInputAssemblyStateCreateInfo input_assembly_inf = 
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        .primitiveRestartEnable = VK_FALSE
    };

    VkViewport viewport =
    {
        .x = 0.0,
        .y = 0.0,
        .width = surf_extent.width,
        .height = surf_extent.height,
        .minDepth = 0.0,
        .maxDepth = 1.0
    };

    VkRect2D scissor =
    {
        .offset = { 0, 0 },
        .extent = surf_extent
    };

    VkPipelineViewportStateCreateInfo viewport_state_inf =
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .pViewports = &viewport,
        .scissorCount = 1,
        .pScissors = &scissor
    };

    VkPipelineRasterizationStateCreateInfo rasterize_inf =
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .depthClampEnable = VK_FALSE,
        .rasterizerDiscardEnable = VK_FALSE,
        .polygonMode = VK_POLYGON_MODE_FILL,
        .cullMode = VK_CULL_MODE_BACK_BIT,
        .frontFace = VK_FRONT_FACE_CLOCKWISE,
        .depthBiasEnable = VK_FALSE,
        .lineWidth = 1.0
    };

    VkPipelineMultisampleStateCreateInfo sampling_inf = 
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
        .sampleShadingEnable = VK_FALSE
    };

    VkPipelineColorBlendAttachmentState col_attach =
    {
        .blendEnable = VK_FALSE,
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT|VK_COLOR_COMPONENT_G_BIT|VK_COLOR_COMPONENT_B_BIT|VK_COLOR_COMPONENT_A_BIT
    };

    VkPipelineColorBlendStateCreateInfo col_blend_inf =
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .logicOpEnable = VK_FALSE,
        .attachmentCount = 1,
        .pAttachments = &col_attach
    };

    VkPipelineLayoutCreateInfo layout_inf =
    {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO
    };

    if (vkCreatePipelineLayout(vk_base -> device, &layout_inf, NULL, &((*vk_view) -> layout)))
        return -1;

    VkGraphicsPipelineCreateInfo pipeline_inf =
    {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .stageCount = 2,
        .pStages = shader_stages_infos,
        .pVertexInputState = &vertex_input_inf,
        .pInputAssemblyState = &input_assembly_inf,
        .pViewportState = &viewport_state_inf,
        .pRasterizationState = &rasterize_inf,
        .pMultisampleState = &sampling_inf,
        .pColorBlendState = &col_blend_inf,
        .layout = (*vk_view) -> layout,
        .renderPass = vk_base -> render_pass,
        .subpass = 0,
        .basePipelineHandle = VK_NULL_HANDLE
    };

    if (vkCreateGraphicsPipelines(vk_base -> device, VK_NULL_HANDLE, 1, &pipeline_inf, NULL, &((*vk_view) -> pipeline)))
        return -1;

    /* Buffers */

    if (vkGetSwapchainImagesKHR(vk_base -> device, (*vk_view) -> chain, &(vk_info -> images_n), (*vk_view) -> imgs))
        return -1;
    
    for (unsigned int i = 0; i < vk_info -> images_n; i++)
    {
        VkImageViewCreateInfo img_view_inf =
        {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = (*vk_view) -> imgs[i],
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = vk_info -> images_format,
            .components.r = VK_COMPONENT_SWIZZLE_IDENTITY,
            .components.g = VK_COMPONENT_SWIZZLE_IDENTITY,
            .components.b = VK_COMPONENT_SWIZZLE_IDENTITY,
            .components.a = VK_COMPONENT_SWIZZLE_IDENTITY,
            .subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .subresourceRange.baseMipLevel = 0,
            .subresourceRange.layerCount = 1,
            .subresourceRange.baseArrayLayer = 0,
            .subresourceRange.layerCount = 1
        };

        if (vkCreateImageView(vk_base -> device, &img_view_inf, NULL, (*vk_view) -> img_views + i))
            return -1;
        
        VkFramebufferCreateInfo framebuf_inf =
        {
            .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
            .renderPass = vk_base -> render_pass,
            .attachmentCount = 1,
            .pAttachments = (*vk_view) -> img_views + i,
            .width = surf_extent.width,
            .height = surf_extent.height,
            .layers = 1
        };

        if (vkCreateFramebuffer(vk_base -> device, &framebuf_inf, NULL, (*vk_view) -> frame_bufs + i))
            return -1;
    }

    VkCommandPoolCreateInfo pool_inf =
    {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .queueFamilyIndex = vk_info -> queue_family_n
    };

    if (vkCreateCommandPool(vk_base -> device, &pool_inf, NULL, &((*vk_view) -> pool)))
        return -1;

    VkCommandBufferAllocateInfo commandbufs_inf =
    {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = (*vk_view) -> pool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = vk_info -> images_n
    };

    if (vkAllocateCommandBuffers(vk_base -> device, &commandbufs_inf, (*vk_view) -> command_bufs))
        return -1;

    VkCommandBufferBeginInfo buf_begin_inf =
    {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO
    };

    VkClearValue clear_col = {{{ 0.0, 0.0, 0.0, 1.0 }}};

    for (unsigned int i = 0; i < vk_info -> images_n; i++)
    {
        VkRenderPassBeginInfo pass_begin_inf =
        {
            .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
            .renderPass = vk_base -> render_pass,
            .framebuffer = (*vk_view) -> frame_bufs[i],
            .renderArea.offset = { 0, 0 },
            .renderArea.extent = surf_extent,
            .clearValueCount = 1,
            .pClearValues = &clear_col
        };

        if (vkBeginCommandBuffer((*vk_view) -> command_bufs[i], &buf_begin_inf))
            return -1;

        vkCmdBeginRenderPass((*vk_view) -> command_bufs[i], &pass_begin_inf, VK_SUBPASS_CONTENTS_INLINE);

        vkCmdBindPipeline((*vk_view) -> command_bufs[i], VK_PIPELINE_BIND_POINT_GRAPHICS, (*vk_view) -> pipeline);

        vkCmdDraw((*vk_view) -> command_bufs[i], 3, 1, 0, 0);

        vkCmdEndRenderPass((*vk_view) -> command_bufs[i]);

        if (vkEndCommandBuffer((*vk_view) -> command_bufs[i]))
            return -1;
    }

    return 0;
}
