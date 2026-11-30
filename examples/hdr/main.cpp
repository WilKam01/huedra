
#include "huedra/core/global.hpp"
#include "huedra/graphics/render_context.hpp"
#include "huedra/math/math.hpp"

using huedra::Ref;

struct Camera
{
    huedra::matrix4 invView;
    huedra::matrix4 invProj;
};

Ref<huedra::Texture> renderToCubeMap()
{
    huedra::HdrTextureData hdrData = huedra::global::resourceManager.loadHdrTextureData(
        "assets/textures/the_sky_is_on_fire_4k.hdr", huedra::TexelChannelFormat::RGBA);
    Ref<huedra::Texture> hdrTexture = huedra::global::graphicsManager.createTexture(hdrData);

    Ref<huedra::Texture> cubeMap = huedra::global::graphicsManager.createTexture(
        huedra::GraphicsDataFormat::RGBA_16_FLOAT, huedra::TextureType::TEX_CUBE, huedra::uvec3(2048, 2048, 1));

    huedra::PipelineBuilder pipeline;
    pipeline.init(huedra::PipelineType::COMPUTE)
        .addShader(huedra::global::resourceManager.loadShaderModule("assets/shaders/hdr_cube_map.slang"),
                   "computeMain");

    huedra::RenderPassBuilder pass;
    pass.init(huedra::RenderPassType::COMPUTE)
        .addResource(huedra::ResourceAccessType::READ, huedra::ShaderStage::COMPUTE, hdrTexture)
        .addResource(huedra::ResourceAccessType::WRITE, huedra::ShaderStage::COMPUTE, cubeMap,
                     huedra::TextureType::TEX_2D_ARRAY)
        .setPipeline(pipeline)
        .setCommands([&hdrTexture, &cubeMap](huedra::RenderContext& context) {
            context.bindTexture(hdrTexture, "hdr");
            context.bindSampler(huedra::SAMPLER_LINEAR, "sampler");
            context.bindTexture(cubeMap, "cubeMap");
            context.dispatch(cubeMap->getExtent().width, cubeMap->getExtent().height, 6);
        });

    huedra::RenderGraphBuilder renderGraph;
    renderGraph.init().addPass("hdr_cube_map", pass);
    huedra::global::graphicsManager.render(renderGraph);

    return cubeMap;
}

void updateCameraControls(huedra::vec3& rot, huedra::vec3& eye, huedra::vec3& right, huedra::vec3& forward,
                          huedra::vec3& up)
{
    static bool lock = false;
    if (huedra::global::input.isKeyPressed(huedra::Keys::ESCAPE))
    {
        lock = !lock;
        if (lock)
        {
            huedra::global::input.setMouseMode(huedra::MouseMode::LOCKED);
        }
        else
        {
            huedra::global::input.setMouseMode(huedra::MouseMode::NORMAL);
        }
        huedra::global::input.setMouseHidden(lock);
    }

    if (huedra::global::input.isKeyPressed(huedra::Keys::ENTER))
    {
        huedra::global::input.setCursor(
            static_cast<huedra::CursorType>((static_cast<huedra::u32>(huedra::global::input.getCursor()) + 1) % 13));
    }

    if (lock)
    {
        huedra::ivec2 mouseDt = huedra::global::input.getMouseDelta();
        rot -= huedra::vec3(static_cast<huedra::f32>(mouseDt.y), static_cast<huedra::f32>(mouseDt.x), 0.0f) * 5.0f *
               huedra::global::timer.dt();
    }
    else
    {
        rot += huedra::vec3(static_cast<huedra::f32>(huedra::global::input.isKeyDown(huedra::Keys::I)) -
                                static_cast<huedra::f32>(huedra::global::input.isKeyDown(huedra::Keys::K)),
                            static_cast<huedra::f32>(huedra::global::input.isKeyDown(huedra::Keys::J)) -
                                static_cast<huedra::f32>(huedra::global::input.isKeyDown(huedra::Keys::L)),
                            static_cast<huedra::f32>(huedra::global::input.isKeyDown(huedra::Keys::O)) -
                                static_cast<huedra::f32>(huedra::global::input.isKeyDown(huedra::Keys::U))) *
               1.0f * huedra::global::timer.dt();
    }

    huedra::matrix3 rMat = huedra::math::rotateZ(huedra::matrix3(1.0f), rot.z) *
                           huedra::math::rotateY(huedra::matrix3(1.0f), rot.y) *
                           huedra::math::rotateX(huedra::matrix3(1.0f), rot.x);

    right = huedra::vec3(rMat(0, 0), rMat(1, 0), rMat(2, 0));
    up = huedra::vec3(rMat(0, 1), rMat(1, 1), rMat(2, 1));
    forward = huedra::vec3(rMat(0, 2), rMat(1, 2), rMat(2, 2));

    huedra::f32 eyeSpeed =
        5.0f + (10.0f * static_cast<huedra::f32>(huedra::global::input.isKeyDown(huedra::Keys::SHIFT)));
    eye += ((static_cast<huedra::f32>(huedra::global::input.isKeyDown(huedra::Keys::D)) -
             static_cast<huedra::f32>(huedra::global::input.isKeyDown(huedra::Keys::A))) *
                right +
            (static_cast<huedra::f32>(huedra::global::input.isKeyDown(huedra::Keys::Q)) -
             static_cast<huedra::f32>(huedra::global::input.isKeyDown(huedra::Keys::E))) *
                up +
            (static_cast<huedra::f32>(huedra::global::input.isKeyDown(huedra::Keys::S)) -
             static_cast<huedra::f32>(huedra::global::input.isKeyDown(huedra::Keys::W))) *
                forward) *
           eyeSpeed * huedra::global::timer.dt();
}

int main()
{
    huedra::global::init();

    Ref<huedra::Window> window = huedra::global::windowManager.addWindow("HDR example", huedra::WindowInput{1280, 720});

    huedra::PipelineBuilder pipeline;
    pipeline.init(huedra::PipelineType::GRAPHICS)
        .addShader(huedra::global::resourceManager.loadShaderModule("assets/shaders/skybox.slang"), "vertexMain")
        .addShader(huedra::global::resourceManager.loadShaderModule("assets/shaders/skybox.slang"), "fragmentMain");

    Ref<huedra::Texture> cubeMap = renderToCubeMap();

    Camera cam;
    Ref<huedra::Buffer> cameraBuffer = huedra::global::graphicsManager.createBuffer(
        huedra::BufferType::DYNAMIC, huedra::HU_BUFFER_USAGE_CONSTANT_BUFFER, sizeof(Camera));

    huedra::vec3 rot;
    huedra::vec3 eye;
    huedra::vec3 right;
    huedra::vec3 forward;
    huedra::vec3 up;
    while (huedra::global::update())
    {
        updateCameraControls(rot, eye, right, forward, up);

        cam.invView = huedra::math::inverse(huedra::math::lookTo(eye, -forward, up));
        cam.invProj = huedra::math::inverse(
            huedra::math::perspective(huedra::math::radians(45.0f),
                                      static_cast<huedra::f32>(window->getScreenSize().width) /
                                          static_cast<huedra::f32>(window->getScreenSize().height),
                                      huedra::vec2(0.01f, 100.0f)));
        cameraBuffer->write(&cam, sizeof(Camera));

        huedra::RenderPassBuilder pass;
        pass.init(huedra::RenderPassType::GRAPHICS)
            .addRenderTarget(window->getRenderTarget(), huedra::vec3(0.125f))
            .setClearRenderTargets(true)
            .addResource(huedra::ResourceAccessType::READ, huedra::ShaderStage::FRAGMENT, cubeMap)
            .setPipeline(pipeline)
            .setCommands([&cubeMap, &cameraBuffer](huedra::RenderContext& context) {
                context.bindBuffer(cameraBuffer, "cam");
                context.bindTexture(cubeMap, "cubeMap");
                context.bindSampler(huedra::SAMPLER_LINEAR, "sampler");
                context.draw(3, 1, 0, 0);
            });

        huedra::RenderGraphBuilder renderGraph;
        renderGraph.init().addPass("hdr", pass);

        huedra::global::graphicsManager.render(renderGraph);
    }

    huedra::global::cleanup();
    return 0;
}