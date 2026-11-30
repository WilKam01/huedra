#pragma once

#include "huedra/core/input/input.hpp"
#include "huedra/core/timer.hpp"
#include "huedra/graphics/graphics_manager.hpp"
#include "huedra/resources/resource_manager.hpp"
#include "huedra/scene/scene_manager.hpp"
#include "huedra/window/window_manager.hpp"

namespace huedra::global {

inline Timer timer;
inline Input input;
inline WindowManager windowManager;
inline GraphicsManager graphicsManager;
inline ResourceManager resourceManager;
inline SceneManager sceneManager;

inline void init()
{
    timer.init();
    windowManager.init();
    graphicsManager.init();
    resourceManager.init();
    sceneManager.init();
}

inline void cleanup()
{
    sceneManager.cleanup();
    resourceManager.cleanup();
    graphicsManager.cleanup();
    windowManager.cleanup();
}

inline bool update()
{
    input.update();
    if (!windowManager.update())
    {
        return false;
    }
    timer.update();
    graphicsManager.update();
    return true;
}

} // namespace huedra::global