#pragma once

#include "huedra/core/types.hpp"
#include "huedra/graphics/pipeline_data.hpp"
#include "huedra/math/vec3.hpp"

namespace huedra {

enum class TextureCategory
{
    COLOR,
    DEPTH,
};

enum class TextureType
{
    TEX_1D,
    TEX_1D_ARRAY,
    TEX_2D,
    TEX_2D_ARRAY,
    TEX_3D,
    TEX_CUBE,
    TEX_CUBE_ARRAY,
};

constexpr auto TEXTURE_TYPE_NAMES =
    std::to_array<std::string_view>({"Texture 1D", "Texture 1D Array", "Texture 2D", "Texture 2D Array", "Texture 3D",
                                     "Texture Cube", "Texture Cube Array"});

constexpr u32 MAX_MIP_LEVELS = ~u32(0u);

struct TextureView
{
    TextureType type{TextureType::TEX_1D};
    u32 arrayOffset{0};
    u32 arrayLength{1};
    u32 mipLevelOffset{0};
    u32 mipLevelCount{MAX_MIP_LEVELS}; // Of those available in texture

    auto operator<=>(const TextureView&) const = default;
};

struct TextureDesc
{
    GraphicsDataFormat format{GraphicsDataFormat::UNDEFINED};
    TextureType type{TextureType::TEX_2D};
    uvec3 extent;
    u32 arrayLength{1};
    u32 mipLevelCount{1};
};

class Texture
{
public:
    Texture();
    virtual ~Texture();

    Texture(const Texture& rhs) = default;
    Texture& operator=(const Texture& rhs) = default;
    Texture(Texture&& rhs) = default;
    Texture& operator=(Texture&& rhs) = default;

    uvec3 getExtent() const { return m_extent; }
    u32 getArrayLength() const { return m_arrayLength; }
    u32 getMipLevelCount() const { return m_mipLevelCount; }
    GraphicsDataFormat getFormat() const { return m_format; }
    TextureType getType() const { return m_type; }
    TextureCategory getCategory() const { return m_category; }
    TextureView getDefaultView() const { return m_defaultView; }

protected:
    void init(uvec3 extent, u32 arrayLength, u32 mipLevelCount, GraphicsDataFormat format, TextureType type,
              TextureCategory category);

private:
    uvec3 m_extent;
    u32 m_arrayLength;
    u32 m_mipLevelCount;
    GraphicsDataFormat m_format{GraphicsDataFormat::UNDEFINED};
    TextureType m_type{TextureType::TEX_2D};
    TextureCategory m_category{TextureCategory::COLOR};
    TextureView m_defaultView;
};

} // namespace huedra