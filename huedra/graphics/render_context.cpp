#include "render_context.hpp"
#include "huedra/core/log.hpp"
#include "huedra/graphics/buffer.hpp"
#include "huedra/graphics/render_pass_builder.hpp"
#include "huedra/graphics/texture.hpp"

namespace huedra {

void RenderContext::bindVertexBuffers(std::vector<Ref<Buffer>> buffers)
{
    if (m_pipeline.getType() != PipelineType::GRAPHICS)
    {
        log::func::error("Could not bind vertex buffers, not using a graphics pipeline");
        return;
    }

    for (u64 i = 0; i < buffers.size(); ++i)
    {
        if (!buffers[i].valid())
        {
            log::func::error("Could not bind vertex buffer: {}. Not valid", i);
            return;
        }
        if ((buffers[i]->getBufferUsage() & HU_BUFFER_USAGE_VERTEX_BUFFER) == 0)
        {
            log::func::error("Could not bind vertex buffer: {}. Buffer usage flag vertex buffer not set", i);
            return;
        }
    }

    bindVertexBuffersImpl(buffers);
}

void RenderContext::bindIndexBuffer(Ref<Buffer> buffer)
{
    if (m_pipeline.getType() != PipelineType::GRAPHICS)
    {
        log::func::error("Could not bind index buffer, not using a graphics pipeline");
        return;
    }

    if (!buffer.valid())
    {
        log::func::error("Could not bind index buffer. Not valid");
        return;
    }

    if ((buffer->getBufferUsage() & HU_BUFFER_USAGE_INDEX_BUFFER) == 0)
    {
        log::func::error("Could not bind index buffer. Buffer usage flag index buffer not set");
        return;
    }

    m_boundIndexBuffer = true;
    bindIndexBufferImpl(buffer);
}

void RenderContext::bindBuffer(Ref<Buffer> buffer, std::string_view name)
{
    if (!buffer.valid())
    {
        log::func::error("Could not bind buffer, reference invalid");
        return;
    }

    std::optional<ResourcePosition> resource = getShaderModule().getResource(name);
    if (!resource.has_value())
    {
        log::func::error("Could not bind buffer, no resource named \"{}\"", name);
        return;
    }

    if (resource.value().info.type != ResourceType::CONSTANT_BUFFER &&
        resource.value().info.type != ResourceType::STRUCTURED_BUFFER)
    {
        log::func::error("Could not bind buffer, \"{}\" is a {}", name,
                         ResourceTypeNames[static_cast<u32>(resource.value().info.type)]);
        return;
    }

    bindBufferImpl(buffer, resource.value().set, resource.value().binding);
}

void RenderContext::bindTexture(Ref<Texture> texture, std::string_view name)
{
    if (!texture.valid())
    {
        log::func::error("Could not bind texture, reference invalid");
        return;
    }

    std::optional<ResourcePosition> resource = getShaderModule().getResource(name);
    if (!resource.has_value())
    {
        log::func::error("Could not bind texture, no resource named \"{}\"", name);
        return;
    }

    if (resource.value().info.type != ResourceType::TEXTURE && resource.value().info.type != ResourceType::RW_TEXTURE)
    {
        log::func::error("Could not bind texture, \"{}\" is a {}", name,
                         ResourceTypeNames[static_cast<u32>(resource.value().info.type)]);
        return;
    }

    std::optional<TextureView> view;
    for (auto input : m_renderPass.getInputs())
    {
        if (input.type == RenderPassReference::Type::TEXTURE && input.texture == texture.get())
        {
            view = input.textureView;
            break;
        }
    }

    if (!view.has_value())
    {
        for (auto output : m_renderPass.getOutputs())
        {
            if (output.type == RenderPassReference::Type::TEXTURE && output.texture == texture.get())
            {
                view = output.textureView;
                break;
            }
        }
    }

    bindTextureImpl(texture, view.value(), resource.value().set, resource.value().binding);
}

void RenderContext::bindSampler(const SamplerSettings& sampler, std::string_view name)
{
    std::optional<ResourcePosition> resource = getShaderModule().getResource(name);
    if (!resource.has_value())
    {
        log::func::error("Could not bind sampler, no resource named \"{}\"", name);
        return;
    }

    if (resource.value().info.type != ResourceType::SAMPLER)
    {
        log::func::error("Could not bind sampler, \"{}\" is a {}", name,
                         ResourceTypeNames[static_cast<u32>(resource.value().info.type)]);
        return;
    }

    bindSamplerImpl(sampler, resource.value().set, resource.value().binding);
}

void RenderContext::setParameter(void* data, u32 size, std::string_view name)
{
    std::optional<ParameterBinding> parameter = getShaderModule().getParameter(name);
    if (!parameter.has_value())
    {
        log::func::error("Could not set parameter, no parameter named \"{}\"", name);
        return;
    }

    if (parameter.value().size != size)
    {
        log::func::error("Could not set parameter \"{}\", got size {}, expected {}", name, size,
                         parameter.value().size);
        return;
    }

    setParameterImpl(data, size, parameter.value().offset, parameter.value().shaderStage);
}

void RenderContext::draw(u32 vertexCount, u32 instanceCount, u32 vertexOffset, u32 instanceOffset)
{
    if (m_pipeline.getType() != PipelineType::GRAPHICS)
    {
        log::func::error("Could not execute draw command, not using a graphics pipeline");
        return;
    }

    drawImpl(vertexCount, instanceCount, vertexOffset, instanceOffset);
}

void RenderContext::drawIndexed(u32 indexCount, u32 instanceCount, u32 indexOffset, u32 instanceOffset)
{
    if (m_pipeline.getType() != PipelineType::GRAPHICS)
    {
        log::func::error("Could not execute draw call, not using a graphics pipeline");
        return;
    }

    if (!m_boundIndexBuffer)
    {
        log::func::error("Could not execute drawIndexed command, no index buffer has been bound");
        return;
    }

    drawIndexedImpl(indexCount, instanceCount, indexOffset, instanceOffset);
}

void RenderContext::dispatchGroups(u32 groupX, u32 groupY, u32 groupZ)
{
    if (m_pipeline.getType() != PipelineType::COMPUTE)
    {
        log::func::error("Could not execute dispatchGroups call, not using a compute pipeline");
        return;
    }

    dispatchImpl(groupX, groupY, groupZ);
}

void RenderContext::dispatch(u32 x, u32 y, u32 z)
{
    if (m_pipeline.getType() != PipelineType::COMPUTE)
    {
        log::func::error("Could not execute dispatch call, not using a compute pipeline");
        return;
    }

    uvec3 computeThreadsPerGroup = getComputeThreadsPerGroup();
    dispatchImpl((x + computeThreadsPerGroup.x - 1) / computeThreadsPerGroup.x,
                 (y + computeThreadsPerGroup.y - 1) / computeThreadsPerGroup.y,
                 (z + computeThreadsPerGroup.z - 1) / computeThreadsPerGroup.z);
}

uvec3 RenderContext::getComputeThreadsPerGroup() { return getShaderModule().getComputeThreadsPerGroup(); }

void RenderContext::init(RenderPassBuilder renderPass, PipelineBuilder pipeline)
{
    m_renderPass = renderPass;
    m_pipeline = pipeline;
    m_boundIndexBuffer = false;
}

} // namespace huedra