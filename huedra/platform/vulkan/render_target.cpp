#include "render_target.hpp"
#include "huedra/core/global.hpp"
#include "huedra/core/log.hpp"
#include "huedra/platform/vulkan/render_pass.hpp"
#include "huedra/platform/vulkan/swapchain.hpp"
#include "huedra/platform/vulkan/type_converter.hpp"

namespace huedra {

void VulkanRenderTarget::init(Device& device, VulkanSwapchain& swapchain, VkFormat format, VkExtent2D extent)
{
    RenderTarget::init(swapchain.renderDepth() ? RenderTargetType::COLOR_AND_DEPTH : RenderTargetType::COLOR,
                       converter::convertVkFormat(format), uvec3(extent.width, extent.height, 1));
    m_device = &device;
    m_swapchain = &swapchain;

    vkGetSwapchainImagesKHR(m_device->getLogical(), m_swapchain->get(), &m_imageCount, nullptr);
    std::vector<VkImage> images(m_imageCount);
    vkGetSwapchainImagesKHR(m_device->getLogical(), m_swapchain->get(), &m_imageCount, images.data());

    m_texture.init(device, images, format, extent, *this);

    if (swapchain.renderDepth())
    {
        m_depthTexture.init(device, TextureCategory::DEPTH, GraphicsDataFormat::UNDEFINED, TextureType::TEX_2D,
                            uvec4(extent.width, extent.height, 1, 1), m_imageCount, this);
    }
}

void VulkanRenderTarget::init(Device& device, RenderTargetType type, GraphicsDataFormat format, TextureType textureType,
                              uvec4 extent)
{
    RenderTarget::init(type, format, uvec3(extent.width, extent.height, extent.depth));
    m_device = &device;
    m_swapchain = nullptr;
    m_imageCount = GraphicsManager::MAX_FRAMES_IN_FLIGHT;

    if (type == RenderTargetType::COLOR || type == RenderTargetType::COLOR_AND_DEPTH)
    {
        m_texture.init(device, TextureCategory::COLOR, format, textureType, extent, m_imageCount, this);
    }
    if (type == RenderTargetType::DEPTH || type == RenderTargetType::COLOR_AND_DEPTH)
    {
        m_depthTexture.init(device, TextureCategory::DEPTH, GraphicsDataFormat::UNDEFINED, textureType, extent,
                            m_imageCount, this);
    }
}

void VulkanRenderTarget::cleanup()
{
    if (getType() == RenderTargetType::COLOR || getType() == RenderTargetType::COLOR_AND_DEPTH)
    {
        m_texture.cleanup();
    }
    if (getType() == RenderTargetType::DEPTH || getType() == RenderTargetType::COLOR_AND_DEPTH)
    {
        m_depthTexture.cleanup();
    }
}

Ref<Texture> VulkanRenderTarget::getColorTexture()
{
    if (usesColor())
    {
        return Ref<Texture>(&m_texture);
    }
    return Ref<Texture>(nullptr);
}

Ref<Texture> VulkanRenderTarget::getDepthTexture()
{
    if (usesDepth())
    {
        return Ref<Texture>(&m_depthTexture);
    }
    return Ref<Texture>(nullptr);
}

void VulkanRenderTarget::setAvailability(bool available) { RenderTarget::setAvailability(available); }

} // namespace huedra
