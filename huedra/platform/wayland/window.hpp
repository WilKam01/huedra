#pragma once

#include "huedra/core/input/keys.hpp"
#include "huedra/core/timer.hpp"
#include "huedra/window/window.hpp"

#include <viewporter-client-protocol.h>
#include <xdg-decoration.h>
#include <xdg-shell.h>

namespace huedra {

class WindowWayland : public Window
{
public:
    WindowWayland() = default;
    ~WindowWayland() override = default;

    WindowWayland(const WindowWayland& rhs) = default;
    WindowWayland& operator=(const WindowWayland& rhs) = default;
    WindowWayland(WindowWayland&& rhs) = default;
    WindowWayland& operator=(WindowWayland&& rhs) = default;

    bool init(std::string_view title, const WindowInput& input, wl_display* wlDisplay, bool graphicsManagerInitialized,
              wl_buffer* backgroundBuffer, wl_compositor* wlCompositor, xdg_wm_base* xdgBase,
              zxdg_decoration_manager_v1* zxdgDecorationManager, wp_viewporter* wpViewporter);
    void cleanup() override;
    bool update() override;

    bool isWithinBounds(ivec2 position, i32 margin = 0) const override;
    bool isWithinScreenBounds(ivec2 position, i32 margin = 0) const override;
    ivec2 getRelativePosition(ivec2 position) const override;
    ivec2 getRelativeScreenPosition(ivec2 position) const override;

    void setTitle(std::string_view title) override;
    void setResolution(uvec2 resolution) override;
    void setPosition(ivec2 position) override;

    void setIsMouseFocused(bool isMouseFocused) { m_isMouseFocused = isMouseFocused; }
    void setLastPointerSerial(u32 serial) { m_lastPointerSerial = serial; }

    wl_display* getDisplay() { return m_display; }
    wl_surface* getSurface() { return m_mainSurface; }
    wl_surface* getCursorSurface() { return m_cursorSurface; }
    bool isMouseFocused() const { return m_isMouseFocused; }
    u32 getLastPointerSerial() const { return m_lastPointerSerial; }

private:
    static void handleSurfaceConfigure(void* data, xdg_surface* shellSurface, u32 serial);
    static void handleToplevelConfigure(void* data, xdg_toplevel* toplevel, i32 width, i32 height, wl_array* states);
    static void handleToplevelClose(void* data, xdg_toplevel* toplevel);

    void resize();

    bool m_isMouseFocused{false};
    u32 m_lastPointerSerial{0};
    uvec2 m_lastScreenSize;
    bool m_graphicsManagerInitialized{false};

    Timer m_updateTimer; // To stop spam sending to wayland compositor on changing parameters (like title)
    std::string m_currentTitle;

    // Per window
    wl_surface* m_mainSurface{nullptr};
    wl_surface* m_cursorSurface{nullptr};
    xdg_surface* m_xdgSurface{nullptr};
    xdg_toplevel* m_xdgToplevel{nullptr};
    zxdg_toplevel_decoration_v1* m_zxdgToplevelDecoration{nullptr};
    wp_viewport* m_viewport{nullptr};

    // References
    wl_display* m_display{nullptr};
    wl_buffer* m_backgroundBuffer{nullptr};

    static constexpr wl_surface_listener wlSurfaceListener{};
    static constexpr xdg_surface_listener xdgSurfaceListener{.configure = handleSurfaceConfigure};
    static constexpr xdg_toplevel_listener xdgToplevelListener{.configure = handleToplevelConfigure,
                                                               .close = handleToplevelClose};
};

} // namespace huedra