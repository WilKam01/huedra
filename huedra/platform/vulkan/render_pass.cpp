#include "render_pass.hpp"
#include "huedra/core/global.hpp"
#include "huedra/core/log.hpp"
#include "huedra/graphics/utils.hpp"
#include "huedra/platform/vulkan/render_target.hpp"
#include "huedra/platform/vulkan/swapchain.hpp"

namespace huedra {

void VulkanRenderPass::init(Device& device, const RenderPassBuilder& builder)
{
    m_device = &device;
    m_builder = builder;
    if (m_builder.getType() == RenderPassType::GRAPHICS)
    {
        for (auto& info : m_builder.getRenderTargets())
        {
            m_targetInfos.push_back(
                {.renderTarget = static_cast<VulkanRenderTarget*>(info.target.get()), .view = info.view});
            if (m_targetInfos.back().renderTarget->getSwapchain() != nullptr)
            {
                m_swapchain = m_targetInfos.back().renderTarget->getSwapchain();
            }
        }
    }
}

void VulkanRenderPass::create()
{
    if (m_builder.getType() == RenderPassType::GRAPHICS)
    {
        createRenderPass();
        if (!m_builder.getPipeline().empty())
        {
            m_pipeline.initGraphics(m_builder.getPipeline(), *m_device, m_renderPass,
                                    static_cast<u32>(m_builder.getRenderTargets().size()));
        }
        createFramebuffers();
    }
    else
    {
        m_pipeline.initCompute(m_builder.getPipeline(), *m_device);
    }
}

void VulkanRenderPass::cleanup()
{
    if (m_builder.getType() == RenderPassType::GRAPHICS)
    {
        cleanupFramebuffers();
        vkDestroyRenderPass(m_device->getLogical(), m_renderPass, nullptr);
    }
    if (!m_builder.getPipeline().empty())
    {
        m_pipeline.cleanup();
    }
}

void VulkanRenderPass::createFramebuffers()
{
    m_framebuffers.resize(m_targetInfos.front().renderTarget->getImageCount());
    for (u64 i = 0; i < m_framebuffers.size(); i++)
    {
        std::vector<VkImageView> attachments;
        for (auto& info : m_targetInfos)
        {
            if (usesColor(m_builder.getRenderTargetUse()))
            {
                attachments.push_back(
                    info.renderTarget->getVkColorTexture().getView(info.view, i % info.renderTarget->getImageCount()));
            }
        }

        if (usesDepth(m_builder.getRenderTargetUse()))
        {
            attachments.push_back(m_targetInfos.front().renderTarget->getVkDepthTexture().getView(
                m_targetInfos.front().view, i % m_targetInfos.front().renderTarget->getImageCount()));
        }

        VkFramebufferCreateInfo framebufferInfo{};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = m_renderPass;
        framebufferInfo.attachmentCount = static_cast<u32>(attachments.size());
        framebufferInfo.pAttachments = attachments.data();
        framebufferInfo.width = m_targetInfos[0].renderTarget->getExtent().width;
        framebufferInfo.height = m_targetInfos[0].renderTarget->getExtent().height;
        framebufferInfo.layers = 1;

        if (vkCreateFramebuffer(m_device->getLogical(), &framebufferInfo, nullptr, &m_framebuffers[i]) != VK_SUCCESS)
        {
            log::func::fatal("Failed to create render target framebuffer!");
        }
    }
}

void VulkanRenderPass::cleanupFramebuffers()
{
    for (auto& framebuffer : m_framebuffers)
    {
        vkDestroyFramebuffer(m_device->getLogical(), framebuffer, nullptr);
    }
    m_framebuffers.clear();
}

void VulkanRenderPass::begin(VkCommandBuffer commandBuffer)
{
    if (m_builder.getType() == RenderPassType::COMPUTE)
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, m_pipeline.get());
        return;
    }

    uvec3 extent = m_targetInfos[0].renderTarget->getExtent();

    VkViewport viewport;
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<f32>(extent.width);
    viewport.height = static_cast<f32>(extent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;

    VkRect2D scissor;
    scissor.offset = {.x = 0, .y = 0};
    scissor.extent = {.width = extent.width, .height = extent.height};

    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = m_renderPass;
    if (m_swapchain != nullptr)
    {
        renderPassInfo.framebuffer = m_framebuffers[m_swapchain->getImageIndex()];
    }
    else
    {
        renderPassInfo.framebuffer = m_framebuffers[global::graphicsManager.getCurrentFrame()];
    }
    renderPassInfo.renderArea.offset = {.x = 0, .y = 0};
    renderPassInfo.renderArea.extent = {.width = extent.width, .height = extent.height};

    std::vector<VkClearValue> clearValues{};
    for (u32 i = 0; i < m_targetInfos.size(); ++i)
    {
        vec3 clearColor = m_builder.getRenderTargets()[i].clearColor;
        if (usesColor(m_builder.getRenderTargetUse()))
        {
            VkClearValue& value = clearValues.emplace_back();
            value.color = {clearColor[0], clearColor[1], clearColor[2], 1.0f};
        }
        if (usesDepth(m_builder.getRenderTargetUse()))
        {
            VkClearValue& value = clearValues.emplace_back();
            value.depthStencil = {.depth = 1.0f, .stencil = 0};
        }
    }
    renderPassInfo.clearValueCount = static_cast<u32>(clearValues.size());
    renderPassInfo.pClearValues = clearValues.data();

    vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
    if (!m_builder.getPipeline().empty())
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline.get());
    }
}

void VulkanRenderPass::end(VkCommandBuffer commandBuffer)
{
    if (m_builder.getType() == RenderPassType::GRAPHICS)
    {
        vkCmdEndRenderPass(commandBuffer);
        for (auto& info : m_targetInfos)
        {
            if (usesColor(m_builder.getRenderTargetUse()))
            {
                info.renderTarget->getVkColorTexture().setLayout(
                    LayoutState{.layout = info.finalColorLayout,
                                .layoutStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                                .arrayOffset = info.view.arrayOffset,
                                .arrayLength = info.view.arrayLength,
                                .mipLevelOffset = info.view.mipLevelOffset,
                                .mipLevelCount = info.view.mipLevelCount});
            }
            if (usesDepth(m_builder.getRenderTargetUse()))
            {
                info.renderTarget->getVkDepthTexture().setLayout(
                    LayoutState{.layout = info.finalDepthLayout,
                                .layoutStage = VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
                                .arrayOffset = info.view.arrayOffset,
                                .arrayLength = info.view.arrayLength,
                                .mipLevelOffset = info.view.mipLevelOffset,
                                .mipLevelCount = info.view.mipLevelCount});
            }
        }
    }
}

void VulkanRenderPass::createRenderPass()
{
    std::vector<VkAttachmentDescription> attachments;
    std::vector<VkAttachmentReference> colorAttachmentRef;
    VkAttachmentReference depthAttachmentRef;
    if (usesColor(m_builder.getRenderTargetUse()))
    {
        VkAttachmentLoadOp loadOp = m_builder.getClearRenderTargets() && usesColor(m_builder.getRenderTargetClearUse())
                                        ? VK_ATTACHMENT_LOAD_OP_CLEAR
                                        : VK_ATTACHMENT_LOAD_OP_LOAD;

        for (auto& info : m_targetInfos)
        {
            VkAttachmentDescription colorAttachment{};
            colorAttachment.format = info.renderTarget->getColorFormat();
            colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
            colorAttachment.loadOp = loadOp;
            colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            colorAttachment.initialLayout = info.initialColorLayout;
            colorAttachment.finalLayout = info.finalColorLayout;

            attachments.push_back(colorAttachment);

            VkAttachmentReference attachmentRef{};
            attachmentRef.attachment = attachments.size() - 1;
            attachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

            colorAttachmentRef.push_back(attachmentRef);
        }
    }

    if (usesDepth(m_builder.getRenderTargetUse()))
    {
        VkAttachmentLoadOp loadOp = m_builder.getClearRenderTargets() && usesDepth(m_builder.getRenderTargetClearUse())
                                        ? VK_ATTACHMENT_LOAD_OP_CLEAR
                                        : VK_ATTACHMENT_LOAD_OP_LOAD;

        VkAttachmentDescription depthAttachment{};
        depthAttachment.format = m_targetInfos.front().renderTarget->getDepthFormat();
        depthAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        depthAttachment.loadOp = loadOp;
        depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        depthAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        depthAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depthAttachment.initialLayout = m_targetInfos.front().initialDepthLayout;
        depthAttachment.finalLayout = m_targetInfos.front().finalDepthLayout;

        attachments.push_back(depthAttachment);

        VkAttachmentReference attachmentRef{};
        attachmentRef.attachment = attachments.size() - 1;
        attachmentRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

        depthAttachmentRef = attachmentRef;
    }

    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = static_cast<u32>(colorAttachmentRef.size());
    subpass.pColorAttachments = colorAttachmentRef.data();
    if (usesDepth(m_builder.getRenderTargetUse()))
    {
        subpass.pDepthStencilAttachment = &depthAttachmentRef;
    }

    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstStageMask =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    dependency.srcAccessMask = 0;

    VkRenderPassCreateInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    renderPassInfo.attachmentCount = static_cast<u32>(attachments.size());
    renderPassInfo.pAttachments = attachments.data();
    renderPassInfo.subpassCount = 1;
    renderPassInfo.pSubpasses = &subpass;
    if (usesColor(m_builder.getRenderTargetUse()))
    {
        renderPassInfo.dependencyCount = 1;
        renderPassInfo.pDependencies = &dependency;
    }

    if (vkCreateRenderPass(m_device->getLogical(), &renderPassInfo, nullptr, &m_renderPass) != VK_SUCCESS)
    {
        log::func::fatal("Failed to create render pass!");
    }
}

} // namespace huedra