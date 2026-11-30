#pragma once

#include "huedra/core/references/ref.hpp"
#include "huedra/core/types.hpp"
#include "huedra/graphics/pipeline_data.hpp"
#include "huedra/graphics/texture.hpp"
#include "huedra/math/vec2.hpp"
#include <array>
#include <string_view>

namespace huedra {

enum class RenderTargetType
{
    COLOR,
    DEPTH,
    COLOR_AND_DEPTH
};
// TODO: Create this automatically? Macro?
constexpr std::array<std::string_view, 3> RenderTargetTypeNames{"Color", "Depth", "Color and Depth"};

class RenderTarget
{
public:
    RenderTarget();
    virtual ~RenderTarget();

    RenderTarget(const RenderTarget& rhs) = default;
    RenderTarget& operator=(const RenderTarget& rhs) = default;
    RenderTarget(RenderTarget&& rhs) = default;
    RenderTarget& operator=(RenderTarget&& rhs) = default;

    virtual Ref<Texture> getColorTexture() = 0;
    virtual Ref<Texture> getDepthTexture() = 0;

    bool isAvailable() const { return m_available; }
    RenderTargetType getType() const { return m_type; }
    GraphicsDataFormat getFormat() const { return m_format; }
    uvec3 getExtent() const { return m_extent; }
    uvec2 getExtent2D() const { return uvec2(m_extent.width, m_extent.height); }
    bool usesColor() const { return m_type == RenderTargetType::COLOR || m_type == RenderTargetType::COLOR_AND_DEPTH; }
    bool usesDepth() const { return m_type == RenderTargetType::DEPTH || m_type == RenderTargetType::COLOR_AND_DEPTH; }

protected:
    void init(RenderTargetType type, GraphicsDataFormat format, uvec3 extent);
    void setAvailability(bool available) { m_available = available; }

private:
    RenderTargetType m_type{RenderTargetType::COLOR};
    GraphicsDataFormat m_format{GraphicsDataFormat::UNDEFINED};
    uvec3 m_extent;
    bool m_available{true};
};

} // namespace huedra