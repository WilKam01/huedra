#include "render_pass_builder.hpp"
#include "huedra/core/constants.hpp"
#include "huedra/core/log.hpp"
#include "huedra/graphics/pipeline_data.hpp"
#include "huedra/graphics/render_context.hpp"
#include "huedra/graphics/render_target.hpp"

namespace huedra {

RenderPassBuilder& RenderPassBuilder::init(RenderPassType type, RenderTargetType renderTargetUse)
{
    m_type = type;
    m_renderTargetUse = renderTargetUse;
    m_commands = nullptr;
    m_inputs.clear();
    m_outputs.clear();
    m_renderTargets.clear();

    return *this;
}

RenderPassBuilder& RenderPassBuilder::setPipeline(const PipelineBuilder& pipeline)
{
    if (pipeline.empty())
    {
        log::func::error("Pipeline invalid, is empty");
        return *this;
    }

    if (m_type == RenderPassType::GRAPHICS && pipeline.getType() != PipelineType::GRAPHICS)
    {
        log::func::error("Pipeline invalid, not a graphics pipeline");
        return *this;
    }

    if (m_type == RenderPassType::COMPUTE && pipeline.getType() != PipelineType::COMPUTE)
    {
        log::func::error("Pipeline invalid, not a compute pipeline");
        return *this;
    }

    if (m_type == RenderPassType::GRAPHICS && !pipeline.getShaderStages().contains(ShaderStage::VERTEX))
    {
        log::func::error("Graphics pipeline invalid, no vertex shader present");
        return *this;
    }

    m_pipeline = pipeline;
    return *this;
}

RenderPassBuilder& RenderPassBuilder::setCommands(const RenderCommands& commands)
{
    m_commands = commands;
    return *this;
}

RenderPassBuilder& RenderPassBuilder::setClearRenderTargets(bool clearRenderTargets, RenderTargetType renderTargetUse)
{
    m_clearTargets = clearRenderTargets;
    m_renderTargetClearUse = renderTargetUse;
    return *this;
}

RenderPassBuilder& RenderPassBuilder::addResource(ResourceAccessType access, ShaderStage shaderStage,
                                                  Ref<Buffer> buffer)
{
    if (!buffer.valid())
    {
        log::func::error("Buffer invalid");
        return *this;
    }

    if ((m_type == RenderPassType::COMPUTE && shaderStage != ShaderStage::COMPUTE) ||
        (m_type == RenderPassType::GRAPHICS && shaderStage == ShaderStage::COMPUTE))
    {
        log::func::error("Incorrect shader stage ({}) provided for render pass ({})",
                         ShaderStageNames[static_cast<u32>(shaderStage)],
                         RENDER_PASS_TYPE_NAMES[static_cast<u32>(m_type)]);
        return *this;
    }

    RenderPassReference reference;
    reference.access = access;
    reference.shaderStage = shaderStage;
    reference.buffer = buffer.get();
    reference.type = RenderPassReference::Type::BUFFER;

    if (access == ResourceAccessType::READ || access == ResourceAccessType::READ_WRITE)
    {
        m_inputs.push_back(reference);
    }

    if (access == ResourceAccessType::WRITE || access == ResourceAccessType::READ_WRITE)
    {
        m_outputs.push_back(reference);
    }

    return *this;
}

RenderPassBuilder& RenderPassBuilder::addResource(ResourceAccessType access, ShaderStage shaderStage,
                                                  Ref<Texture> texture)
{
    if (!texture.valid())
    {
        log::func::error("Texture invalid");
        return *this;
    }

    TextureView view;
    view.type = texture->getType();
    view.arrayOffset = 0;
    switch (view.type)
    {
    case TextureType::TEX_1D:
    case TextureType::TEX_2D:
    case TextureType::TEX_3D:
        view.arrayLength = 1;
        break;
    case TextureType::TEX_1D_ARRAY:
    case TextureType::TEX_2D_ARRAY:
        view.arrayLength = texture->getArrayLength();
        break;
    case TextureType::TEX_CUBE:
        view.arrayLength = 6;
        break;
    case TextureType::TEX_CUBE_ARRAY:
        view.arrayLength = 6 * texture->getArrayLength();
        break;
    default:
        break;
    }

    return addResource(access, shaderStage, texture, view);
}

RenderPassBuilder& RenderPassBuilder::addResource(ResourceAccessType access, ShaderStage shaderStage,
                                                  Ref<Texture> texture, TextureType viewType)
{
    if (!texture.valid())
    {
        log::func::error("Texture invalid");
        return *this;
    }

    std::optional<TextureView> view = validateView(viewType, texture);
    if (!view.has_value())
    {
        return *this;
    }

    return addResource(access, shaderStage, texture, view.value());
}

RenderPassBuilder& RenderPassBuilder::addResource(ResourceAccessType access, ShaderStage shaderStage,
                                                  Ref<Texture> texture, TextureView view)
{
    if (!texture.valid())
    {
        log::func::error("Texture invalid");
        return *this;
    }

    if ((m_type == RenderPassType::COMPUTE && shaderStage != ShaderStage::COMPUTE) ||
        (m_type == RenderPassType::GRAPHICS && shaderStage == ShaderStage::COMPUTE))
    {
        log::func::error("Incorrect shader stage ({}) provided for render pass ({})",
                         ShaderStageNames[static_cast<u32>(shaderStage)],
                         RENDER_PASS_TYPE_NAMES[static_cast<u32>(m_type)]);
        return *this;
    }

    RenderPassReference reference;
    reference.access = access;
    reference.shaderStage = shaderStage;
    reference.texture = texture.get();
    reference.type = RenderPassReference::Type::TEXTURE;

    // Validate view
    std::optional<TextureView> validatedView = validateView(view, texture);
    if (!validatedView.has_value())
    {
        return *this;
    }
    reference.textureView = validatedView.value();

    if (access == ResourceAccessType::READ || access == ResourceAccessType::READ_WRITE)
    {
        m_inputs.push_back(reference);
    }

    if (access == ResourceAccessType::WRITE || access == ResourceAccessType::READ_WRITE)
    {
        m_outputs.push_back(reference);
    }

    return *this;
}

RenderPassBuilder& RenderPassBuilder::addRenderTarget(Ref<RenderTarget> renderTarget, vec3 clearColor)
{
    if (!renderTarget.valid() || !renderTarget->isAvailable())
    {
        log::func::error("Render target not available");
        return *this;
    }

    Ref<Texture> texture = renderTarget->getColorTexture();
    if (!renderTarget->usesColor())
    {
        texture = renderTarget->getDepthTexture();
    }

    TextureView view;
    view.type = texture->getType();
    view.arrayOffset = 0;
    switch (view.type)
    {
    case TextureType::TEX_1D:
    case TextureType::TEX_2D:
    case TextureType::TEX_3D:
        view.arrayLength = 1;
        break;
    case TextureType::TEX_1D_ARRAY:
    case TextureType::TEX_2D_ARRAY:
        view.arrayLength = texture->getArrayLength();
        break;
    case TextureType::TEX_CUBE:
        view.arrayLength = 6;
        break;
    case TextureType::TEX_CUBE_ARRAY:
        view.arrayLength = 6 * texture->getArrayLength();
        break;
    default:
        break;
    }
    view.mipLevelCount = 1; // Only one mip level can be used when rendering

    return addRenderTarget(renderTarget, view, clearColor);
}

RenderPassBuilder& RenderPassBuilder::addRenderTarget(Ref<RenderTarget> renderTarget, TextureType viewType,
                                                      vec3 clearColor)
{
    if (!renderTarget.valid() || !renderTarget->isAvailable())
    {
        log::func::error("Render target not available");
        return *this;
    }

    Ref<Texture> texture = renderTarget->getColorTexture();
    if (!renderTarget->usesColor())
    {
        texture = renderTarget->getDepthTexture();
    }

    std::optional<TextureView> view = validateView(viewType, texture);
    if (!view.has_value())
    {
        return *this;
    }
    view.value().mipLevelCount = 1; // Only one mip can be used when rendering

    return addRenderTarget(renderTarget, view.value(), clearColor);
}

RenderPassBuilder& RenderPassBuilder::addRenderTarget(Ref<RenderTarget> renderTarget, TextureView view, vec3 clearColor)
{
    if (!renderTarget.valid() || !renderTarget->isAvailable())
    {
        log::func::error("Render target not available");
        return *this;
    }

    if (m_type != RenderPassType::GRAPHICS)
    {
        log::func::error("Could not add render target to non graphics render pass");
        return *this;
    }

    // May not be valid depending on render target use
    if (renderTarget->getType() != RenderTargetType::COLOR_AND_DEPTH)
    {
        if (m_renderTargetUse == RenderTargetType::COLOR && !renderTarget->usesColor() ||
            m_renderTargetUse == RenderTargetType::DEPTH && !renderTarget->usesDepth() ||
            m_renderTargetUse == RenderTargetType::COLOR_AND_DEPTH)
        {
            log::func::error(
                R"(Could not add render target to render pass. Type "{}" is not supported for target use "{}")",
                RenderTargetTypeNames[static_cast<u32>(renderTarget->getType())],
                RenderTargetTypeNames[static_cast<u32>(m_renderTargetUse)]);
            return *this;
        }
    }

    Ref<Texture> texture = renderTarget->getColorTexture();
    if (!renderTarget->usesColor())
    {
        texture = renderTarget->getDepthTexture();
    }

    std::optional<TextureView> validatedView = validateView(view, texture);
    if (!validatedView.has_value())
    {
        return *this;
    }

    if (validatedView.value().mipLevelCount != 1)
    {
        log::func::error("Multiple mip levels are not supported for render targets, use 1 instead");
        return *this;
    }

    m_renderTargets.push_back({.target = renderTarget, .view = validatedView.value(), .clearColor = clearColor});
    return *this;
}

u64 RenderPassBuilder::generateHash()
{
    u64 hash = constants::FNV_OFFSET;
    auto combineHash = [&hash](u64 val) { hash ^= val * constants::FNV_PRIME; };
    auto u64Hash = std::hash<u64>();

    combineHash(u64Hash(static_cast<u64>(m_type)));
    combineHash(u64Hash(static_cast<u64>(m_clearTargets)));
    combineHash(u64Hash(static_cast<u64>(m_renderTargetUse)));
    combineHash(u64Hash(static_cast<u64>(m_renderTargetClearUse)));
    combineHash(m_pipeline.generateHash());

    combineHash(u64Hash(m_inputs.size()));
    for (auto& in : m_inputs)
    {
        combineHash(u64Hash(static_cast<u64>(in.access)));
    }

    combineHash(u64Hash(m_outputs.size()));
    for (auto& out : m_outputs)
    {
        combineHash(u64Hash(static_cast<u64>(out.access)));
    }

    combineHash(u64Hash(m_renderTargets.size()));
    for (auto& renderTarget : m_renderTargets)
    {
        combineHash(u64Hash(*std::bit_cast<u64*>(renderTarget.target.get())));
    }

    return hash;
}

std::optional<TextureView> RenderPassBuilder::validateView(TextureType viewType, Ref<Texture> texture)
{
    TextureView view;
    view.type = viewType;
    view.arrayOffset = 0;
    switch (texture->getType())
    {
    case TextureType::TEX_1D:
    case TextureType::TEX_2D:
    case TextureType::TEX_3D:
        if (texture->getType() != viewType)
        {
            log::func::error("Incompatible texture view type, {} can't be represented as a {}",
                             TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                             TEXTURE_TYPE_NAMES[static_cast<u32>(viewType)]);
            return std::nullopt;
        }
        view.arrayLength = 1;
        break;
    case TextureType::TEX_1D_ARRAY:
        if (viewType != TextureType::TEX_1D && viewType != TextureType::TEX_1D_ARRAY)
        {
            log::func::error("Incompatible texture view type, {} can't be represented as a {}",
                             TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                             TEXTURE_TYPE_NAMES[static_cast<u32>(viewType)]);
            return std::nullopt;
        }
        view.arrayLength = texture->getArrayLength();

        if (viewType == TextureType::TEX_1D)
        {
            log::func::warn("Viewing {} as {} without specifying array element, defaulting to 0",
                            TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                            TEXTURE_TYPE_NAMES[static_cast<u32>(viewType)]);

            view.arrayOffset = 0;
            view.arrayLength = 1;
        }
        break;
    case TextureType::TEX_2D_ARRAY:
        if (viewType != TextureType::TEX_2D && viewType != TextureType::TEX_2D_ARRAY)
        {
            log::func::error("Incompatible texture view type, {} can't be represented as a {}",
                             TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                             TEXTURE_TYPE_NAMES[static_cast<u32>(viewType)]);
            return std::nullopt;
        }
        view.arrayLength = texture->getArrayLength();

        if (viewType == TextureType::TEX_2D)
        {
            log::func::warn("Viewing {} as {} without specifying array element, defaulting to 0",
                            TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                            TEXTURE_TYPE_NAMES[static_cast<u32>(viewType)]);

            view.arrayOffset = 0;
            view.arrayLength = 1;
        }
        break;
    case TextureType::TEX_CUBE:
        if (viewType != TextureType::TEX_CUBE && viewType != TextureType::TEX_2D &&
            viewType != TextureType::TEX_2D_ARRAY)
        {
            log::func::error("Incompatible texture view type, {} can't be represented as a {}",
                             TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                             TEXTURE_TYPE_NAMES[static_cast<u32>(viewType)]);
            return std::nullopt;
        }
        view.arrayLength = 6;

        if (viewType == TextureType::TEX_2D)
        {
            log::func::warn("Viewing {} as {} without specifying array element, defaulting to 0",
                            TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                            TEXTURE_TYPE_NAMES[static_cast<u32>(viewType)]);

            view.arrayOffset = 0;
            view.arrayLength = 1;
        }
        break;
    case TextureType::TEX_CUBE_ARRAY:
        if (viewType != TextureType::TEX_CUBE_ARRAY && viewType != TextureType::TEX_CUBE &&
            viewType != TextureType::TEX_2D && viewType != TextureType::TEX_2D_ARRAY)
        {
            log::func::error("Incompatible texture view type, {} can't be represented as a {}",
                             TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                             TEXTURE_TYPE_NAMES[static_cast<u32>(viewType)]);
            return std::nullopt;
        }
        view.arrayLength = 6 * texture->getArrayLength();

        if (viewType != TextureType::TEX_CUBE_ARRAY)
        {
            log::func::warn("Viewing {} as {} without specifying array element, defaulting to 0",
                            TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                            TEXTURE_TYPE_NAMES[static_cast<u32>(viewType)]);

            view.arrayOffset = 0;
            view.arrayLength = 1;
        }
        view.arrayLength = 6 * texture->getArrayLength();
        break;
    default:
        break;
    }

    return view;
}

std::optional<TextureView> RenderPassBuilder::validateView(TextureView view, Ref<Texture> texture)
{
    if (view.mipLevelCount == MAX_MIP_LEVELS)
    {
        view.mipLevelCount = texture->getMipLevelCount();
    }

    if (view.mipLevelOffset + view.mipLevelCount > texture->getMipLevelCount())
    {
        log::func::error(
            "Incompatible texture view type, mip level range (offset={}, count={}) outside of {} count: {}",
            view.mipLevelOffset, view.mipLevelCount, TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
            texture->getMipLevelCount());
        return std::nullopt;
    }

    switch (texture->getType())
    {
    case TextureType::TEX_1D:
    case TextureType::TEX_2D:
    case TextureType::TEX_3D:
        if (texture->getType() != view.type)
        {
            log::func::error("Incompatible texture view type, {} can't be represented as a {}",
                             TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                             TEXTURE_TYPE_NAMES[static_cast<u32>(view.type)]);
            return std::nullopt;
        }

        view.arrayOffset = 0;
        view.arrayLength = 1;
        break;
    case TextureType::TEX_1D_ARRAY:
        if (view.type != TextureType::TEX_1D && view.type != TextureType::TEX_1D_ARRAY)
        {
            log::func::error("Incompatible texture view type, {} can't be represented as a {}",
                             TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                             TEXTURE_TYPE_NAMES[static_cast<u32>(view.type)]);
            return std::nullopt;
        }

        if (view.type == TextureType::TEX_1D_ARRAY)
        {
            if (view.arrayOffset + view.arrayLength > texture->getArrayLength())
            {
                log::func::error(
                    "Incompatible texture view type, array range (offset={}, length={}) outside of {} length: {}",
                    view.arrayOffset, view.arrayLength, TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                    texture->getArrayLength());
                return std::nullopt;
            }
        }
        else
        {
            if (view.arrayOffset >= texture->getArrayLength())
            {
                log::func::error("Incompatible texture view type, array range (offset={}) outside of {} length: {}",
                                 view.arrayOffset, TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                                 texture->getArrayLength());
                return std::nullopt;
            }
            view.arrayLength = 1;
        }
        break;
    case TextureType::TEX_2D_ARRAY:
        if (view.type != TextureType::TEX_2D && view.type != TextureType::TEX_2D_ARRAY)
        {
            log::func::error("Incompatible texture view type, {} can't be represented as a {}",
                             TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                             TEXTURE_TYPE_NAMES[static_cast<u32>(view.type)]);
            return std::nullopt;
        }

        if (view.type == TextureType::TEX_2D_ARRAY)
        {
            if (view.arrayOffset + view.arrayLength > texture->getArrayLength())
            {
                log::func::error(
                    "Incompatible texture view type, array range (offset={}, length={}) outside of {} length: {}",
                    view.arrayOffset, view.arrayLength, TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                    texture->getArrayLength());
                return std::nullopt;
            }
        }
        else
        {
            if (view.arrayOffset >= texture->getArrayLength())
            {
                log::func::error("Incompatible texture view type, array range (offset={}) outside of {} length: {}",
                                 view.arrayOffset, TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                                 texture->getArrayLength());
                return std::nullopt;
            }
            view.arrayLength = 1;
        }
        break;
    case TextureType::TEX_CUBE:
        if (view.type != TextureType::TEX_CUBE && view.type != TextureType::TEX_2D &&
            view.type != TextureType::TEX_2D_ARRAY)
        {
            log::func::error("Incompatible texture view type, {} can't be represented as a {}",
                             TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                             TEXTURE_TYPE_NAMES[static_cast<u32>(view.type)]);
            return std::nullopt;
        }

        if (view.type == TextureType::TEX_2D_ARRAY)
        {
            if (view.arrayOffset + view.arrayLength > texture->getArrayLength())
            {
                log::func::error(
                    "Incompatible texture view type, array range (offset={}, length={}) outside of {} length: {}",
                    view.arrayOffset, view.arrayLength, TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                    texture->getArrayLength());
                return std::nullopt;
            }
        }
        else if (view.type == TextureType::TEX_2D)
        {
            if (view.arrayOffset >= texture->getArrayLength())
            {
                log::func::error("Incompatible texture view type, array range (offset={}) outside of {} length: {}",
                                 view.arrayOffset, TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                                 texture->getArrayLength());
                return std::nullopt;
            }
            view.arrayLength = 1;
        }
        else if (view.type == TextureType::TEX_CUBE)
        {
            view.arrayOffset = 0;
            view.arrayLength = 6;
        }
        break;
    case TextureType::TEX_CUBE_ARRAY:
        if (view.type != TextureType::TEX_CUBE_ARRAY && view.type != TextureType::TEX_CUBE &&
            view.type != TextureType::TEX_2D && view.type != TextureType::TEX_2D_ARRAY)
        {
            log::func::error("Incompatible texture view type, {} can't be represented as a {}",
                             TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                             TEXTURE_TYPE_NAMES[static_cast<u32>(view.type)]);
            return std::nullopt;
        }

        if (view.type == TextureType::TEX_CUBE_ARRAY)
        {
            if (view.arrayOffset + view.arrayLength > texture->getArrayLength() / 6)
            {
                log::func::error(
                    "Incompatible texture view type, array range (offset={}, length={}) outside of {} length: {}",
                    view.arrayOffset, view.arrayLength, TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                    texture->getArrayLength() / 6);
                return std::nullopt;
            }
        }
        else if (view.type == TextureType::TEX_2D_ARRAY)
        {
            if (view.arrayOffset + view.arrayLength > texture->getArrayLength())
            {
                log::func::error(
                    "Incompatible texture view type, array range (offset={}, length={}) outside of {} length: {}",
                    view.arrayOffset, view.arrayLength, TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                    texture->getArrayLength());
                return std::nullopt;
            }
        }
        else if (view.type == TextureType::TEX_CUBE)
        {
            if (view.arrayOffset + 6 > texture->getArrayLength())
            {
                log::func::error("Incompatible texture view type, array range (offset={} + 6) outside of {} length: {}",
                                 view.arrayOffset, TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                                 texture->getArrayLength());
                return std::nullopt;
            }
            view.arrayLength = 6;
        }
        else if (view.type == TextureType::TEX_2D)
        {
            if (view.arrayOffset >= texture->getArrayLength())
            {
                log::func::error("Incompatible texture view type, array range (offset={}) outside of {} length: {}",
                                 view.arrayOffset, TEXTURE_TYPE_NAMES[static_cast<u32>(texture->getType())],
                                 texture->getArrayLength());
                return std::nullopt;
            }
            view.arrayLength = 1;
        }
        break;
    default:
        break;
    }

    return view;
}

} // namespace huedra