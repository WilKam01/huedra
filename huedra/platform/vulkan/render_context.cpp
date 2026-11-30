#include "render_context.hpp"
#include "huedra/graphics/buffer.hpp"
#include "huedra/graphics/pipeline_data.hpp"
#include "huedra/platform/vulkan/context.hpp"
#include "huedra/platform/vulkan/type_converter.hpp"

namespace huedra {

void VulkanRenderContext::init(VkCommandBuffer commandBuffer, VulkanContext* context, VulkanRenderPass* renderPass,
                               DescriptorHandler& descriptorHandler)
{
    m_commandBuffer = commandBuffer;
    m_context = context;
    m_renderPass = renderPass;
    m_descriptorHandler = &descriptorHandler;
    m_descriptorHandler->resetSetInstance();

    RenderContext::init(renderPass->getBuilder(), renderPass->getPipeline().getBuilder());
}

void VulkanRenderContext::bindVertexBuffersImpl(std::vector<Ref<Buffer>> buffers)
{
    std::vector<VkBuffer> vkBuffers(buffers.size());
    std::vector<VkDeviceSize> offsets(buffers.size(), 0);
    for (u64 i = 0; i < buffers.size(); ++i)
    {
        vkBuffers[i] = static_cast<VulkanBuffer*>(buffers[i].get())->get();
    }

    vkCmdBindVertexBuffers(m_commandBuffer, 0, static_cast<u32>(vkBuffers.size()), vkBuffers.data(), offsets.data());
}

void VulkanRenderContext::bindIndexBufferImpl(Ref<Buffer> buffer)
{
    VkBuffer vkBuffer = static_cast<VulkanBuffer*>(buffer.get())->get();
    vkCmdBindIndexBuffer(m_commandBuffer, vkBuffer, 0, VK_INDEX_TYPE_UINT32);
}

void VulkanRenderContext::bindBufferImpl(Ref<Buffer> buffer, u32 set, u32 binding)
{
    m_descriptorHandler->writeBuffer(*static_cast<VulkanBuffer*>(buffer.get()), set, binding);
}

void VulkanRenderContext::bindTextureImpl(Ref<Texture> texture, TextureView view, u32 set, u32 binding)
{
    m_descriptorHandler->writeTexture(*static_cast<VulkanTexture*>(texture.get()), view, set, binding);
}

void VulkanRenderContext::bindSamplerImpl(const SamplerSettings& sampler, u32 set, u32 binding)
{
    m_descriptorHandler->writeSampler(m_context->getSampler(sampler), set, binding);
}

void VulkanRenderContext::setParameterImpl(void* data, u32 size, u32 offset, ShaderStage shaderStage)
{
    vkCmdPushConstants(m_commandBuffer, m_renderPass->getPipeline().getLayout(),
                       converter::convertShaderStage(m_renderPass->getPipelineType(), shaderStage), offset, size, data);
}

void VulkanRenderContext::drawImpl(u32 vertexCount, u32 instanceCount, u32 vertexOffset, u32 instanceOffset)
{
    m_descriptorHandler->bindSets(m_commandBuffer);
    vkCmdDraw(m_commandBuffer, vertexCount, instanceCount, vertexOffset, instanceOffset);
    m_descriptorHandler->updateSetInstance();
}

void VulkanRenderContext::drawIndexedImpl(u32 indexCount, u32 instanceCount, u32 indexOffset, u32 instanceOffset)
{
    m_descriptorHandler->bindSets(m_commandBuffer);
    vkCmdDrawIndexed(m_commandBuffer, indexCount, instanceCount, indexOffset, 0, instanceOffset);
    m_descriptorHandler->updateSetInstance();
}

void VulkanRenderContext::dispatchImpl(u32 x, u32 y, u32 z)
{
    m_descriptorHandler->bindSets(m_commandBuffer);
    vkCmdDispatch(m_commandBuffer, x, y, z);
    m_descriptorHandler->updateSetInstance();
}

} // namespace huedra