#include "graphics_manager.hpp"
#include "huedra/core/log.hpp"

#ifdef VULKAN
#include "huedra/platform/vulkan/context.hpp"
#elif defined(METAL)
#include "huedra/platform/metal/context.hpp"
#endif

namespace huedra {

void GraphicsManager::init()
{
#ifdef VULKAN
    m_context = new VulkanContext();
#elif defined(METAL)
    m_context = new MetalContext();
#endif

    m_context->init();
    m_slangContext.init();
}

void GraphicsManager::cleanup()
{
    m_slangContext.cleanup();
    m_context->cleanup();
    delete m_context;
    m_context = nullptr;
}

void GraphicsManager::update() { m_context->prepareSwapchains(); }

void GraphicsManager::render(RenderGraphBuilder& builder)
{
    if (!builder.empty())
    {
        builder.generateHash();
        if (m_context->setRenderGraph(builder))
        {
            m_context->render();
            m_currentFrame = (m_currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
        }
    }
}

Ref<Buffer> GraphicsManager::createBuffer(BufferType type, u32 usage, u64 size, void* data)
{
    if (usage == HU_BUFFER_USAGE_UNDEFINED)
    {
        log::func::error("Could not create buffer, buffer usage is undefined");
        return Ref<Buffer>(nullptr);
    }

    if (size == 0)
    {
        log::func::error("Could not create buffer, size is 0");
        return Ref<Buffer>(nullptr);
    }

    return Ref<Buffer>(m_context->createBuffer(type, static_cast<BufferUsageFlags>(usage), size, data));
}

Ref<Texture> GraphicsManager::createTexture(const TextureData& textureData, u32 mipLevelCount)
{
    if (textureData.width == 0 || textureData.height == 0)
    {
        log::func::error("Could not create texture, width and height can't be 0");
        return Ref<Texture>(nullptr);
    }
    if (textureData.format == GraphicsDataFormat::UNDEFINED)
    {
        log::func::error("Could not create texture, format has be defined");
        return Ref<Texture>(nullptr);
    }
    if (textureData.texelSize == 0 || textureData.texels.empty())
    {
        log::func::error("Could not create texture, invalid texture data provided");
        return Ref<Texture>(nullptr);
    }
    u32 maxMipLevels = std::floor(std::log2(std::max(textureData.width, textureData.height))) + 1;
    u32 actualMipLevels = mipLevelCount == MAX_MIP_LEVELS ? maxMipLevels : mipLevelCount;
    if (actualMipLevels == 0 || actualMipLevels > maxMipLevels)
    {
        log::func::error("Could not create texture, mip level count out of range, [1..{}] allowed, got {}",
                         maxMipLevels, actualMipLevels);
        return Ref<Texture>(nullptr);
    }

    return Ref<Texture>(m_context->createTexture(textureData, actualMipLevels));
}

Ref<Texture> GraphicsManager::createTexture(const HdrTextureData& textureData, u32 mipLevelCount)
{
    if (textureData.width == 0 || textureData.height == 0)
    {
        log::func::error("Could not create texture, width and height can't be 0");
        return Ref<Texture>(nullptr);
    }
    if (textureData.format == GraphicsDataFormat::UNDEFINED)
    {
        log::func::error("Could not create texture, format has be defined");
        return Ref<Texture>(nullptr);
    }
    if (textureData.texelSize == 0 || textureData.texels.empty())
    {
        log::func::error("Could not create texture, invalid texture data provided");
        return Ref<Texture>(nullptr);
    }
    u32 maxMipLevels = std::floor(std::log2(std::max(textureData.width, textureData.height))) + 1;
    u32 actualMipLevels = mipLevelCount == MAX_MIP_LEVELS ? maxMipLevels : mipLevelCount;
    if (actualMipLevels == 0 || actualMipLevels > maxMipLevels)
    {
        log::func::error("Could not create texture, mip level count out of range, [1..{}] allowed, got {}",
                         maxMipLevels, actualMipLevels);
        return Ref<Texture>(nullptr);
    }

    return Ref<Texture>(m_context->createTexture(textureData, mipLevelCount));
}

Ref<Texture> GraphicsManager::createTexture(TextureDesc desc)
{
    bool depthRequired{desc.type == TextureType::TEX_1D_ARRAY || desc.type == TextureType::TEX_2D_ARRAY ||
                       desc.type == TextureType::TEX_CUBE_ARRAY || desc.type == TextureType::TEX_3D};
    if (desc.extent.width == 0 || desc.extent.height == 0 || (desc.extent.depth == 0 && depthRequired))
    {
        log::func::error("Could not create render target, extent is not valid: {}", desc.extent);
        return Ref<Texture>(nullptr);
    }
    if (desc.format == GraphicsDataFormat::UNDEFINED)
    {
        log::func::error("Could not create render target, format has be defined");
        return Ref<Texture>(nullptr);
    }
    u32 maxMipLevels = std::floor(std::log2(std::max(desc.extent.width, desc.extent.height))) + 1;
    desc.mipLevelCount = desc.mipLevelCount == MAX_MIP_LEVELS ? maxMipLevels : desc.mipLevelCount;
    if (desc.mipLevelCount == 0 || desc.mipLevelCount > maxMipLevels)
    {
        log::func::error("Could not create texture, mip level count out of range, [1..{}] allowed, got {}",
                         maxMipLevels, desc.mipLevelCount);
        return Ref<Texture>(nullptr);
    }

    return Ref<Texture>(m_context->createTexture(desc));
}

Ref<RenderTarget> GraphicsManager::createRenderTarget(RenderTargetType type, TextureDesc desc)
{
    bool depthRequired{desc.type == TextureType::TEX_1D_ARRAY || desc.type == TextureType::TEX_2D_ARRAY ||
                       desc.type == TextureType::TEX_CUBE_ARRAY || desc.type == TextureType::TEX_3D};
    if (desc.extent.width == 0 || desc.extent.height == 0 || (desc.extent.depth == 0 && depthRequired))
    {
        log::func::error("Could not create render target, extent is not valid: {}", desc.extent);
        return Ref<RenderTarget>(nullptr);
    }
    if (desc.format == GraphicsDataFormat::UNDEFINED)
    {
        log::func::error("Could not create render target, format has be defined");
        return Ref<RenderTarget>(nullptr);
    }
    u32 maxMipLevels = std::floor(std::log2(std::max(desc.extent.width, desc.extent.height))) + 1;
    desc.mipLevelCount = desc.mipLevelCount == MAX_MIP_LEVELS ? maxMipLevels : desc.mipLevelCount;
    if (desc.mipLevelCount == 0 || desc.mipLevelCount > maxMipLevels)
    {
        log::func::error("Could not create texture, mip level count out of range, [1..{}] allowed, got {}",
                         maxMipLevels, desc.mipLevelCount);
        return Ref<RenderTarget>(nullptr);
    }

    return Ref<RenderTarget>(m_context->createRenderTarget(type, desc));
}

ShaderModule GraphicsManager::createShaderModule(std::string_view name, const u8* sourceCode, u64 sourceCodeLength)
{
    // Need to create string from source for null termination
    std::string sourceString(std::bit_cast<const char*>(sourceCode),
                             std::bit_cast<const char*>(sourceCode) + sourceCodeLength);
    return m_slangContext.createModule(name, sourceString);
}

ShaderModule GraphicsManager::createShaderModule(std::string_view name, std::string& sourceString)
{
    return m_slangContext.createModule(name, sourceString);
}

CompiledShaderModule GraphicsManager::compileAndLinkShaderModules(const std::map<ShaderStage, ShaderInput>& inputs)
{
    return m_slangContext.compileAndLinkModules(inputs);
}

void GraphicsManager::removeBuffer(Ref<Buffer> buffer)
{
    if (!buffer.valid())
    {
        log::func::warn("Could not remove buffer, ref is invalid");
        return;
    }

    m_context->removeBuffer(buffer.get());
}

void GraphicsManager::removeTexture(Ref<Texture> texture)
{
    if (!texture.valid())
    {
        log::func::warn("Could not remove texture, ref is invalid");
        return;
    }

    m_context->removeTexture(texture.get());
}

void GraphicsManager::removeRenderTarget(Ref<RenderTarget> renderTarget)
{
    if (!renderTarget.valid())
    {
        log::func::warn("Could not remove render target, ref is invalid");
        return;
    }

    m_context->removeRenderTarget(renderTarget.get());
}

void GraphicsManager::createSwapchain(Window* window, bool renderDepth)
{
    m_context->createSwapchain(window, renderDepth);
}

void GraphicsManager::removeSwapchain(u64 index) { m_context->removeSwapchain(index); }
}; // namespace huedra