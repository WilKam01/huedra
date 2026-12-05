#include "texture.hpp"
#include "huedra/core/references/reference_counter.hpp"

namespace huedra {

Texture::Texture() { ReferenceCounter::addResource(static_cast<void*>(this)); }

Texture::~Texture() { ReferenceCounter::removeResource(static_cast<void*>(this)); }

void Texture::init(uvec3 extent, u32 arrayLength, u32 mipLevelCount, GraphicsDataFormat format, TextureType type,
                   TextureCategory category)
{
    m_extent = extent;
    m_arrayLength = arrayLength;
    m_mipLevelCount = mipLevelCount;
    m_format = format;
    m_type = type;
    m_category = category;
    m_defaultView = TextureView{.type = type,
                                .arrayOffset = 0,
                                .arrayLength = arrayLength,
                                .mipLevelOffset = 0,
                                .mipLevelCount = mipLevelCount};
}

} // namespace huedra