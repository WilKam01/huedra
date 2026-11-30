#include "render_target.hpp"
#include "huedra/core/references/ref.hpp"

namespace huedra {

RenderTarget::RenderTarget() { ReferenceCounter::addResource(static_cast<void*>(this)); }

RenderTarget::~RenderTarget() { ReferenceCounter::removeResource(static_cast<void*>(this)); }

void RenderTarget::init(RenderTargetType type, GraphicsDataFormat format, uvec3 extent)
{
    m_type = type;
    m_format = format;
    m_extent = extent;
    m_available = true;
}

} // namespace huedra