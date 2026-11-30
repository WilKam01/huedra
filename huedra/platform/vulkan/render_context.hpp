#pragma once

#include "huedra/graphics/render_context.hpp"
#include "huedra/platform/vulkan/buffer.hpp"
#include "huedra/platform/vulkan/descriptor_handler.hpp"
#include "huedra/platform/vulkan/render_pass.hpp"

namespace huedra {

class VulkanContext;

class VulkanRenderContext : public RenderContext
{
public:
    VulkanRenderContext() = default;
    ~VulkanRenderContext() override = default;

    VulkanRenderContext(const VulkanRenderContext& rhs) = delete;
    VulkanRenderContext& operator=(const VulkanRenderContext& rhs) = delete;
    VulkanRenderContext(VulkanRenderContext&& rhs) = delete;
    VulkanRenderContext& operator=(VulkanRenderContext&& rhs) = delete;

    void init(VkCommandBuffer commandBuffer, VulkanContext* context, VulkanRenderPass* renderPass,
              DescriptorHandler& descriptorHandler);

private:
    void bindVertexBuffersImpl(std::vector<Ref<Buffer>> buffers) override;
    void bindIndexBufferImpl(Ref<Buffer> buffer) override;

    void bindBufferImpl(Ref<Buffer> buffer, u32 set, u32 binding) override;
    void bindTextureImpl(Ref<Texture> texture, TextureView view, u32 set, u32 binding) override;
    void bindSamplerImpl(const SamplerSettings& sampler, u32 set, u32 binding) override;
    void setParameterImpl(void* data, u32 size, u32 offset, ShaderStage shaderStage) override;

    void drawImpl(u32 vertexCount, u32 instanceCount, u32 vertexOffset, u32 instanceOffset) override;
    void drawIndexedImpl(u32 indexCount, u32 instanceCount, u32 indexOffset, u32 instanceOffset) override;
    void dispatchImpl(u32 x, u32 y, u32 z) override;

    const CompiledShaderModule& getShaderModule() override { return m_renderPass->getPipeline().getShaderModule(); }

    VkCommandBuffer m_commandBuffer{nullptr};
    VulkanContext* m_context{nullptr};
    VulkanRenderPass* m_renderPass{nullptr};
    DescriptorHandler* m_descriptorHandler{nullptr};

    bool m_boundIndexBuffer{false};
};

} // namespace huedra