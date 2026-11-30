#include "render_target.hpp"
#include "huedra/core/global.hpp"
#include "huedra/graphics/render_target.hpp"
#include "huedra/graphics/texture.hpp"
#include "huedra/platform/metal/swapchain.hpp"

namespace huedra {

void MetalRenderTarget::init(id<MTLDevice> device, RenderTargetType type, GraphicsDataFormat format, u32 width,
                             u32 height, MetalSwapchain* swapchain)
{
    RenderTarget::init(type, format, width, height);
    m_device = device;
    m_swapchain = swapchain;

    if (usesColor())
    {
        m_colorTexture.init(m_device, this, TextureCategory::COLOR, format, width, height,
                            GraphicsManager::MAX_FRAMES_IN_FLIGHT);
    }

    if (usesDepth())
    {
        m_depthTexture.init(m_device, this, TextureCategory::DEPTH, format, width, height,
                            GraphicsManager::MAX_FRAMES_IN_FLIGHT);
    }
}

void MetalRenderTarget::recreate(u32 width, u32 height)
{
    RenderTarget::init(getType(), getFormat(), width, height);

    if (usesColor())
    {
        m_colorTexture.cleanup();
        m_colorTexture.init(m_device, this, TextureCategory::COLOR, getFormat(), width, height,
                            GraphicsManager::MAX_FRAMES_IN_FLIGHT);
    }

    if (usesDepth())
    {
        m_depthTexture.cleanup();
        m_depthTexture.init(m_device, this, TextureCategory::DEPTH, getFormat(), width, height,
                            GraphicsManager::MAX_FRAMES_IN_FLIGHT);
    }
}

void MetalRenderTarget::cleanup()
{
    if (usesColor())
    {
        m_colorTexture.cleanup();
    }

    if (usesDepth())
    {
        m_depthTexture.cleanup();
    }
}

Ref<Texture> MetalRenderTarget::getColorTexture()
{
    if (usesColor())
    {
        return Ref<Texture>(&m_colorTexture);
    }
    return Ref<Texture>(nullptr);
}

Ref<Texture> MetalRenderTarget::getDepthTexture()
{
    if (usesDepth())
    {
        return Ref<Texture>(&m_depthTexture);
    }
    return Ref<Texture>(nullptr);
}

void MetalRenderTarget::setAvailability(bool available) { RenderTarget::setAvailability(available); }

} // namespace huedra