#include "texture.hpp"
#include "huedra/core/global.hpp"
#include "huedra/core/log.hpp"
#include "huedra/platform/vulkan/buffer.hpp"
#include "huedra/platform/vulkan/pipeline.hpp"
#include "huedra/platform/vulkan/render_target.hpp"
#include "huedra/platform/vulkan/swapchain.hpp"
#include "huedra/platform/vulkan/type_converter.hpp"

namespace huedra {

void VulkanTexture::init(Device& device, u32 width, u32 height, GraphicsDataFormat dataFormat, VkFormat format,
                         VkImage image, VkDeviceMemory memory)
{
    Texture::init(uvec3(width, height, 1), 1, dataFormat, TextureType::TEX_2D, TextureCategory::COLOR);

    m_device = &device;
    m_externallyCreated = false;
    m_format = format;

    m_images.push_back(image);
    m_memories.push_back(memory);
    m_imageLayouts.resize(1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    m_layoutStages.resize(1, VK_PIPELINE_STAGE_TRANSFER_BIT);
}

void VulkanTexture::init(Device& device, TextureCategory category, GraphicsDataFormat format, TextureType textureType,
                         uvec4 extent, u32 imageCount, VulkanRenderTarget* renderTarget)
{
    m_device = &device;
    m_renderTarget = renderTarget;
    m_externallyCreated = false;
    m_format = findFormat(category, format);

    m_images.resize(imageCount);
    m_memories.resize(imageCount);
    m_imageLayouts.resize(imageCount, VK_IMAGE_LAYOUT_UNDEFINED);
    m_layoutStages.resize(imageCount, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT);

    VkImageUsageFlags usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT;
    if (category == TextureCategory::COLOR)
    {
        usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    }
    else
    {
        usage |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    }

    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.mipLevels = 1;
    imageInfo.format = m_format;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageInfo.usage = usage;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.flags = 0;

    if (textureType == TextureType::TEX_2D_ARRAY || textureType == TextureType::TEX_CUBE ||
        textureType == TextureType::TEX_CUBE_ARRAY)
    {
        imageInfo.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    }

    uvec3 actualExtent;
    switch (textureType)
    {
    case TextureType::TEX_1D:
        imageInfo.imageType = VK_IMAGE_TYPE_1D;
        imageInfo.extent = {.width = extent.width, .height = 1, .depth = 1};
        imageInfo.arrayLayers = 1;
        actualExtent = uvec3(extent.width, 1, 1);
        break;
    case TextureType::TEX_1D_ARRAY:
        imageInfo.imageType = VK_IMAGE_TYPE_1D;
        imageInfo.arrayLayers = extent.layer;
        actualExtent = uvec3(extent.width, 1, 1);
        break;
    case TextureType::TEX_2D:
        imageInfo.imageType = VK_IMAGE_TYPE_2D;
        imageInfo.extent = {.width = extent.width, .height = extent.height, .depth = 1};
        imageInfo.arrayLayers = 1;
        actualExtent = uvec3(extent.width, extent.height, 1);
        break;
    case TextureType::TEX_2D_ARRAY:
        imageInfo.imageType = VK_IMAGE_TYPE_2D;
        imageInfo.extent = {.width = extent.width, .height = extent.height, .depth = 1};
        imageInfo.arrayLayers = extent.layer;
        actualExtent = uvec3(extent.width, extent.height, 1);
        break;
    case TextureType::TEX_CUBE:
        imageInfo.imageType = VK_IMAGE_TYPE_2D;
        imageInfo.extent = {.width = extent.width, .height = extent.height, .depth = 1};
        imageInfo.arrayLayers = 6;
        actualExtent = uvec3(extent.width, extent.height, 1);
        break;
    case TextureType::TEX_CUBE_ARRAY:
        imageInfo.imageType = VK_IMAGE_TYPE_2D;
        imageInfo.extent = {.width = extent.width, .height = extent.height, .depth = 1};
        imageInfo.arrayLayers = 6 * extent.layer;
        actualExtent = uvec3(extent.width, extent.height, 1);
        break;
    case TextureType::TEX_3D:
        imageInfo.imageType = VK_IMAGE_TYPE_3D;
        imageInfo.extent = {.width = extent.width, .height = extent.height, .depth = extent.depth};
        imageInfo.arrayLayers = 1;
        actualExtent = uvec3(extent.width, extent.height, extent.depth);
        break;
    default:
        break;
    }

    for (u64 i = 0; i < m_images.size(); ++i)
    {
        if (vkCreateImage(m_device->getLogical(), &imageInfo, nullptr, &m_images[i]) != VK_SUCCESS)
        {
            log::func::fatal("Failed to create image!");
        }

        VkMemoryRequirements memRequirements;
        vkGetImageMemoryRequirements(m_device->getLogical(), m_images[i], &memRequirements);

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memRequirements.size;
        allocInfo.memoryTypeIndex =
            m_device->findMemoryType(memRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

        if (vkAllocateMemory(m_device->getLogical(), &allocInfo, nullptr, &m_memories[i]) != VK_SUCCESS)
        {
            log::func::fatal("Failed to allocate image memory!");
        }

        vkBindImageMemory(m_device->getLogical(), m_images[i], m_memories[i], 0);
    }

    Texture::init(actualExtent, imageInfo.arrayLayers, format, textureType, category);
}

void VulkanTexture::init(Device& device, std::vector<VkImage> images, VkFormat format, VkExtent2D extent,
                         VulkanRenderTarget& renderTarget)
{
    Texture::init(uvec3(extent.width, extent.height, 1), 1, converter::convertVkFormat(format), TextureType::TEX_2D,
                  TextureCategory::COLOR);

    m_device = &device;
    m_renderTarget = &renderTarget;
    m_externallyCreated = true;
    m_format = format;

    m_images = std::move(images);
    m_memories.resize(m_images.size());
    m_imageLayouts.resize(m_images.size(), VK_IMAGE_LAYOUT_UNDEFINED);
    m_layoutStages.resize(m_images.size(), VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT);
}

void VulkanTexture::cleanup()
{
    for (auto [key, imageViews] : m_imageViews)
    {
        for (auto view : imageViews)
        {
            vkDestroyImageView(m_device->getLogical(), view, nullptr);
        }
    }

    if (!m_externallyCreated)
    {
        for (u64 i = 0; i < m_images.size(); ++i)
        {
            vkDestroyImage(m_device->getLogical(), m_images[i], nullptr);
            vkFreeMemory(m_device->getLogical(), m_memories[i], nullptr);
        }
    }
    m_imageViews.clear();
    m_images.clear();
    m_memories.clear();
    m_imageLayouts.clear();
    m_layoutStages.clear();
    m_renderTarget = nullptr;
}

u32 VulkanTexture::getIndex() const
{
    if (m_renderTarget)
    {
        return (m_renderTarget->getSwapchain() != nullptr ? m_renderTarget->getSwapchain()->getImageIndex()
                                                          : global::graphicsManager.getCurrentFrame());
    }
    return 0;
}

VkFormat VulkanTexture::findFormat(TextureCategory category, GraphicsDataFormat format)
{
    if (category == TextureCategory::DEPTH)
    {
        return m_device->findDepthFormat();
    }

    VkFormat vkFormat = converter::convertDataFormat(format);
    VkFormatProperties formatProperties;
    vkGetPhysicalDeviceFormatProperties(m_device->getPhysical(), vkFormat, &formatProperties);

    if ((formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) != 0u)
    {
        return vkFormat;
    }

    log::func::fatal("Failed to find supported format!");
    return VK_FORMAT_UNDEFINED;
}

VkImageView VulkanTexture::getImageView(TextureView view, u32 index)
{
    if (!m_imageViews.contains(view))
    {
        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.format = m_format;
        viewInfo.subresourceRange.aspectMask =
            getCategory() == TextureCategory::COLOR ? VK_IMAGE_ASPECT_COLOR_BIT : VK_IMAGE_ASPECT_DEPTH_BIT;
        viewInfo.subresourceRange.baseMipLevel = 0;
        viewInfo.subresourceRange.levelCount = 1;
        viewInfo.subresourceRange.baseArrayLayer = view.arrayOffset;
        viewInfo.subresourceRange.layerCount = view.arrayLength;

        switch (view.type)
        {
        case TextureType::TEX_1D:
            viewInfo.viewType = VK_IMAGE_VIEW_TYPE_1D;
            break;
        case TextureType::TEX_1D_ARRAY:
            viewInfo.viewType = VK_IMAGE_VIEW_TYPE_1D_ARRAY;
            break;
        case TextureType::TEX_2D:
            viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
            break;
        case TextureType::TEX_2D_ARRAY:
            viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY;
            break;
        case TextureType::TEX_CUBE:
            viewInfo.viewType = VK_IMAGE_VIEW_TYPE_CUBE;
            break;
        case TextureType::TEX_CUBE_ARRAY:
            viewInfo.viewType = VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;
            break;
        case TextureType::TEX_3D:
            viewInfo.viewType = VK_IMAGE_VIEW_TYPE_3D;
            break;
        default:
            break;
        }

        std::vector<VkImageView> views(m_images.size());
        for (u64 i = 0; i < m_images.size(); ++i)
        {
            viewInfo.image = m_images[i];

            if (vkCreateImageView(m_device->getLogical(), &viewInfo, nullptr, &views[i]) != VK_SUCCESS)
            {
                log::func::fatal("Failed to create image view!");
            }
        }

        m_imageViews.insert(std::make_pair(view, views));
    }
    return m_imageViews[view][index];
}

} // namespace huedra