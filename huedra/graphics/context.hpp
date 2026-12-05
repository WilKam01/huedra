#pragma once

#include "huedra/core/types.hpp"
#include "huedra/graphics/render_graph_builder.hpp"
#include "huedra/math/vec4.hpp"
#include "huedra/resources/texture/data.hpp"
#include "huedra/window/window.hpp"

namespace huedra {

class Buffer;
class Texture;

class GraphicalContext
{

public:
    GraphicalContext() = default;
    virtual ~GraphicalContext() = default;

    GraphicalContext(const GraphicalContext& rhs) = delete;
    GraphicalContext& operator=(const GraphicalContext& rhs) = delete;
    GraphicalContext(GraphicalContext&& rhs) = delete;
    GraphicalContext& operator=(GraphicalContext&& rhs) = delete;

    virtual void init() = 0;
    virtual void cleanup() = 0;

    virtual void createSwapchain(Window* window, bool renderDepth) = 0;
    virtual void removeSwapchain(u64 index) = 0;

    virtual Buffer* createBuffer(BufferType type, BufferUsageFlags usage, u64 size, void* data) = 0;
    virtual Texture* createTexture(const TextureData& textureData, u32 mipLevelCount) = 0;
    virtual Texture* createTexture(const HdrTextureData& textureData, u32 mipLevelCount) = 0;
    virtual Texture* createTexture(const TextureDesc& desc) = 0;
    virtual RenderTarget* createRenderTarget(RenderTargetType type, const TextureDesc& desc) = 0;

    virtual void removeBuffer(Buffer* buffer) = 0;
    virtual void removeTexture(Texture* texture) = 0;
    virtual void removeRenderTarget(RenderTarget* renderTarget) = 0;

    virtual void prepareSwapchains() = 0;
    virtual bool setRenderGraph(RenderGraphBuilder& builder) = 0;
    virtual void render() = 0;

private:
};

} // namespace huedra