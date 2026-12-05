#pragma once

#include "huedra/graphics/pipeline_data.hpp"
#include "huedra/graphics/texture.hpp"
#include "huedra/math/vec4.hpp"
#include "huedra/platform/vulkan/command_pool.hpp"
#include "huedra/platform/vulkan/device.hpp"
#include "huedra/resources/texture/data.hpp"

namespace huedra {

class VulkanRenderTarget;

struct LayoutState
{
    VkImageLayout layout{VK_IMAGE_LAYOUT_UNDEFINED};
    VkPipelineStageFlags layoutStage{VK_PIPELINE_STAGE_NONE};
    u32 arrayOffset{0};
    u32 arrayLength{1};
    u32 mipLevelOffset{0};
    u32 mipLevelCount{1};
};

class VulkanTexture : public Texture
{
public:
    VulkanTexture() = default;
    ~VulkanTexture() = default;

    VulkanTexture(const VulkanTexture& rhs) = default;
    VulkanTexture& operator=(const VulkanTexture& rhs) = default;
    VulkanTexture(VulkanTexture&& rhs) = default;
    VulkanTexture& operator=(VulkanTexture&& rhs) = default;

    void init(Device& device, u32 width, u32 height, GraphicsDataFormat dataFormat, u32 mipLevelCount, VkFormat format,
              VkImage image, VkDeviceMemory memory); // Static texture
    void init(Device& device, TextureCategory category, const TextureDesc& desc, u32 imageCount,
              VulkanRenderTarget* renderTarget); // Render target texture (or custom texture)
    void init(Device& device, std::vector<VkImage> images, VkFormat format, VkExtent2D extent,
              VulkanRenderTarget& renderTarget); // Render target texture with swap chain
    void cleanup();

    VkImage get() const { return m_images[getIndex()]; }
    VkImageView getView(TextureView view) { return getImageView(view, getIndex()); }
    VkImageView getView(TextureView view, u32 index) { return getImageView(view, index); }
    VkImageLayout getLayout() const { return m_imageLayouts[getIndex()].layout; }
    VkPipelineStageFlags getLayoutStage() const { return m_imageLayouts[getIndex()].layoutStage; }
    VulkanRenderTarget* getRenderTarget() const { return m_renderTarget; }
    VkFormat getFormat() const { return m_format; }

    void setLayout(const LayoutState& layout) { m_imageLayouts[getIndex()] = layout; }
    bool isLayoutCompatible(const LayoutState& desiredLayout);

private:
    u32 getIndex() const;
    VkFormat findFormat(TextureCategory category, GraphicsDataFormat format);
    VkImageView getImageView(TextureView view, u32 index);

    void createImageViews(VkImageAspectFlags aspectFlags);

    Device* m_device{nullptr};
    VulkanRenderTarget* m_renderTarget{nullptr};
    bool m_externallyCreated{false};

    VkFormat m_format{VK_FORMAT_UNDEFINED};
    std::vector<VkImage> m_images;
    std::vector<VkDeviceMemory> m_memories;
    std::map<TextureView, std::vector<VkImageView>> m_imageViews;
    std::vector<LayoutState> m_imageLayouts;
};

} // namespace huedra