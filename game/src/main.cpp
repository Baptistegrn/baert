// Single-file Diligent Engine (D3D11, static) + SDL3 + hlslpp sprite demo.
// Draws 50 animated, tinted sprites using one dynamic constant buffer.
// The sprite texture is generated in code, so no asset files are needed.

#include <algorithm>
#include <cmath>
#include <vector>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "hlsl++.h"

#include "Graphics/GraphicsEngineD3D11/interface/EngineFactoryD3D11.h"
#include "Graphics/GraphicsEngine/interface/RenderDevice.h"
#include "Graphics/GraphicsEngine/interface/DeviceContext.h"
#include "Graphics/GraphicsEngine/interface/SwapChain.h"
#include "Graphics/GraphicsTools/interface/GraphicsUtilities.h"
#include "Graphics/GraphicsTools/interface/MapHelper.hpp"
#include "Common/interface/RefCntAutoPtr.hpp"

using namespace Diligent;

namespace
{

constexpr int    kWindowWidth  = 1280;
constexpr int    kWindowHeight = 720;
constexpr size_t kSpriteCount  = 50;
constexpr Uint32 kTextureSize  = 64;

// ---------------------------------------------------------------------------
// Shaders. The quad is generated from SV_VertexID (triangle strip, 4 vertices).
// ---------------------------------------------------------------------------

const char* kSpriteHLSL = R"(
cbuffer Sprite
{
    float4 g_Rect;     // xy = top-left (pixels), zw = size (pixels)
    float4 g_Uv;       // xy = uv min, zw = uv max
    float4 g_Color;    // tint
    float4 g_Screen;   // xy = render target size (pixels)
};

struct PSIn
{
    float4 Pos   : SV_POSITION;
    float2 Uv    : TEXCOORD0;
    float4 Color : COLOR0;
};

PSIn VSMain(uint id : SV_VertexID)
{
    float2 corner = float2(id & 1, id >> 1);
    float2 px     = g_Rect.xy + corner * g_Rect.zw;
    float2 ndc    = px / g_Screen.xy * 2.0 - 1.0;

    PSIn o;
    o.Pos   = float4(ndc.x, -ndc.y, 0.0, 1.0);
    o.Uv    = lerp(g_Uv.xy, g_Uv.zw, corner);
    o.Color = g_Color;
    return o;
}

Texture2D    g_Texture;
SamplerState g_Texture_sampler;

float4 PSMain(PSIn i) : SV_TARGET
{
    return g_Texture.Sample(g_Texture_sampler, i.Uv) * i.Color;
}
)";

// ---------------------------------------------------------------------------
// Data
// ---------------------------------------------------------------------------

struct SpriteCB
{
    hlslpp::float4 rect;
    hlslpp::float4 uv;
    hlslpp::float4 color;
    hlslpp::float4 screen;
};

struct Sprite
{
    hlslpp::float4 rect;   // x, y, w, h in pixels
    hlslpp::float4 uv;     // u0, v0, u1, v1
    hlslpp::float4 tint;
};

struct App
{
    SDL_Window* window = nullptr;
    Uint32      width  = 0;   // pixel size
    Uint32      height = 0;

    RefCntAutoPtr<IRenderDevice>          device;
    RefCntAutoPtr<IDeviceContext>         ctx;
    RefCntAutoPtr<ISwapChain>             swapChain;
    RefCntAutoPtr<IPipelineState>         pso;
    RefCntAutoPtr<IShaderResourceBinding> srb;
    RefCntAutoPtr<IBuffer>                cb;
    RefCntAutoPtr<ITexture>               texture;

    std::vector<Sprite> sprites;
};

// ---------------------------------------------------------------------------
// Window
// ---------------------------------------------------------------------------

void UpdatePixelSize(App& app)
{
    int w = 0;
    int h = 0;
    SDL_GetWindowSizeInPixels(app.window, &w, &h);
    app.width  = static_cast<Uint32>(std::max(w, 0));
    app.height = static_cast<Uint32>(std::max(h, 0));
}

bool InitWindow(App& app)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
        return false;

    app.window = SDL_CreateWindow("sprites", kWindowWidth, kWindowHeight, SDL_WINDOW_RESIZABLE);
    if (app.window == nullptr)
        return false;

    UpdatePixelSize(app);
    return true;
}

void* GetHwnd(SDL_Window* window)
{
    SDL_PropertiesID props = SDL_GetWindowProperties(window);
    return SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
}

// ---------------------------------------------------------------------------
// Device and swap chain
// ---------------------------------------------------------------------------

bool InitDeviceAndSwapChain(App& app)
{
    IEngineFactoryD3D11* factory = GetEngineFactoryD3D11();

    EngineD3D11CreateInfo engineCI;
    factory->CreateDeviceAndContextsD3D11(engineCI, &app.device, &app.ctx);
    if (!app.device)
        return false;

    SwapChainDesc scDesc;   // zero width/height = use the window size
    scDesc.ColorBufferFormat = TEX_FORMAT_RGBA8_UNORM_SRGB;
    scDesc.DepthBufferFormat = TEX_FORMAT_UNKNOWN;   // 2D sprites, no depth buffer

    Win32NativeWindow native{GetHwnd(app.window)};
    factory->CreateSwapChainD3D11(app.device, app.ctx, scDesc, FullScreenModeDesc{}, native, &app.swapChain);
    return app.swapChain != nullptr;
}

// ---------------------------------------------------------------------------
// Pipeline
// ---------------------------------------------------------------------------

RefCntAutoPtr<IShader> CreateShader(App& app, SHADER_TYPE type, const char* name, const char* entry)
{
    ShaderCreateInfo ci;
    ci.SourceLanguage                  = SHADER_SOURCE_LANGUAGE_HLSL;
    ci.Source                          = kSpriteHLSL;
    ci.EntryPoint                      = entry;
    ci.Desc.ShaderType                 = type;
    ci.Desc.Name                       = name;
    ci.Desc.UseCombinedTextureSamplers = true;

    RefCntAutoPtr<IShader> shader;
    app.device->CreateShader(ci, &shader);
    return shader;
}

void SetupAlphaBlend(GraphicsPipelineDesc& gp)
{
    RenderTargetBlendDesc& rt = gp.BlendDesc.RenderTargets[0];
    rt.BlendEnable    = True;
    rt.SrcBlend       = BLEND_FACTOR_SRC_ALPHA;
    rt.DestBlend      = BLEND_FACTOR_INV_SRC_ALPHA;
    rt.BlendOp        = BLEND_OPERATION_ADD;
    rt.SrcBlendAlpha  = BLEND_FACTOR_ONE;
    rt.DestBlendAlpha = BLEND_FACTOR_INV_SRC_ALPHA;
}

void SetupGraphicsState(App& app, GraphicsPipelineDesc& gp)
{
    const SwapChainDesc& sc = app.swapChain->GetDesc();

    gp.NumRenderTargets             = 1;
    gp.RTVFormats[0]                = sc.ColorBufferFormat;
    gp.DSVFormat                    = TEX_FORMAT_UNKNOWN;
    gp.PrimitiveTopology            = PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    gp.RasterizerDesc.CullMode      = CULL_MODE_NONE;
    gp.DepthStencilDesc.DepthEnable = False;
    SetupAlphaBlend(gp);
}

// Constant buffer is static (bound once), texture is mutable (per SRB),
// sampler is baked into the PSO. Use FILTER_TYPE_POINT here for pixel art.
void SetupResourceLayout(PipelineResourceLayoutDesc& layout)
{
    static const ShaderResourceVariableDesc vars[] = {
        {SHADER_TYPE_PIXEL, "g_Texture", SHADER_RESOURCE_VARIABLE_TYPE_MUTABLE}};

    static const ImmutableSamplerDesc samplers[] = {
        {SHADER_TYPE_PIXEL, "g_Texture",
         SamplerDesc{FILTER_TYPE_LINEAR, FILTER_TYPE_LINEAR, FILTER_TYPE_LINEAR,
                     TEXTURE_ADDRESS_CLAMP, TEXTURE_ADDRESS_CLAMP, TEXTURE_ADDRESS_CLAMP}}};

    layout.DefaultVariableType  = SHADER_RESOURCE_VARIABLE_TYPE_STATIC;
    layout.Variables            = vars;
    layout.NumVariables         = 1;
    layout.ImmutableSamplers    = samplers;
    layout.NumImmutableSamplers = 1;
}

bool InitPipeline(App& app)
{
    RefCntAutoPtr<IShader> vs = CreateShader(app, SHADER_TYPE_VERTEX, "Sprite VS", "VSMain");
    RefCntAutoPtr<IShader> ps = CreateShader(app, SHADER_TYPE_PIXEL, "Sprite PS", "PSMain");
    if (!vs || !ps)
        return false;

    GraphicsPipelineStateCreateInfo ci;
    ci.PSODesc.Name         = "Sprite PSO";
    ci.PSODesc.PipelineType = PIPELINE_TYPE_GRAPHICS;
    ci.pVS                  = vs;
    ci.pPS                  = ps;
    SetupGraphicsState(app, ci.GraphicsPipeline);
    SetupResourceLayout(ci.PSODesc.ResourceLayout);

    app.device->CreateGraphicsPipelineState(ci, &app.pso);
    return app.pso != nullptr;
}

// ---------------------------------------------------------------------------
// Resources: constant buffer, procedural texture, SRB
// ---------------------------------------------------------------------------

std::vector<Uint32> MakeSpritePixels(Uint32 n)
{
    std::vector<Uint32> px(static_cast<size_t>(n) * n);
    for (Uint32 y = 0; y < n; ++y)
    {
        for (Uint32 x = 0; x < n; ++x)
        {
            const float u     = (static_cast<float>(x) + 0.5f) / static_cast<float>(n) * 2.f - 1.f;
            const float v     = (static_cast<float>(y) + 0.5f) / static_cast<float>(n) * 2.f - 1.f;
            const float d     = std::sqrt(u * u + v * v);
            const float a     = std::clamp((1.f - d) * 8.f, 0.f, 1.f);
            const Uint32 grey = (((x / 8) + (y / 8)) & 1u) ? 255u : 190u;
            const Uint32 alpha = static_cast<Uint32>(a * 255.f);
            px[y * n + x] = (alpha << 24) | (grey << 16) | (grey << 8) | grey;
        }
    }
    return px;
}

bool InitTexture(App& app)
{
    const std::vector<Uint32> pixels = MakeSpritePixels(kTextureSize);

    TextureDesc desc;
    desc.Name      = "Sprite texture";
    desc.Type      = RESOURCE_DIM_TEX_2D;
    desc.Width     = kTextureSize;
    desc.Height    = kTextureSize;
    desc.Format    = TEX_FORMAT_RGBA8_UNORM_SRGB;
    desc.BindFlags = BIND_SHADER_RESOURCE;
    desc.Usage     = USAGE_IMMUTABLE;

    TextureSubResData sub{pixels.data(), kTextureSize * sizeof(Uint32)};
    TextureData       data{&sub, 1};
    app.device->CreateTexture(desc, &data, &app.texture);
    return app.texture != nullptr;
}

bool InitBindings(App& app)
{
    CreateUniformBuffer(app.device, sizeof(SpriteCB), "Sprite CB", &app.cb);
    if (!app.cb)
        return false;

    // Static variables must be bound before the SRB is created.
    app.pso->GetStaticVariableByName(SHADER_TYPE_VERTEX, "Sprite")->Set(app.cb);
    app.pso->CreateShaderResourceBinding(&app.srb, true);

    app.srb->GetVariableByName(SHADER_TYPE_PIXEL, "g_Texture")
        ->Set(app.texture->GetDefaultView(TEXTURE_VIEW_SHADER_RESOURCE));
    return true;
}

// ---------------------------------------------------------------------------
// Sprites
// ---------------------------------------------------------------------------

Sprite MakeSprite(size_t index)
{
    const float i = static_cast<float>(index);

    Sprite s;
    s.rect = hlslpp::float4(0.f, 0.f, 64.f, 64.f);
    s.uv   = hlslpp::float4(0.f, 0.f, 1.f, 1.f);   // full texture; use sub-rects for atlases
    s.tint = hlslpp::float4(0.5f + 0.5f * std::sin(i * 0.7f),
                            0.5f + 0.5f * std::sin(i * 1.3f + 2.f),
                            0.5f + 0.5f * std::sin(i * 1.9f + 4.f),
                            1.f);
    return s;
}

void InitSprites(App& app)
{
    app.sprites.reserve(kSpriteCount);
    for (size_t i = 0; i < kSpriteCount; ++i)
        app.sprites.push_back(MakeSprite(i));
}

void AnimateSprite(Sprite& s, size_t index, float t, float screenW, float screenH)
{
    const float phase = static_cast<float>(index) * 0.37f;
    const float cx    = screenW * 0.5f + std::sin(t * 0.6f + phase) * screenW * 0.35f;
    const float cy    = screenH * 0.5f + std::cos(t * 0.8f + phase * 1.3f) * screenH * 0.35f;
    const float size  = 48.f + 32.f * (0.5f + 0.5f * std::sin(t + phase));

    s.rect = hlslpp::float4(cx - size * 0.5f, cy - size * 0.5f, size, size);
}

void AnimateSprites(App& app, float t)
{
    const float w = static_cast<float>(app.width);
    const float h = static_cast<float>(app.height);
    for (size_t i = 0; i < app.sprites.size(); ++i)
        AnimateSprite(app.sprites[i], i, t, w, h);
}

// ---------------------------------------------------------------------------
// Rendering
// ---------------------------------------------------------------------------

void UploadSprite(App& app, const Sprite& s)
{
    MapHelper<SpriteCB> cb(app.ctx, app.cb, MAP_WRITE, MAP_FLAG_DISCARD);
    cb->rect   = s.rect;
    cb->uv     = s.uv;
    cb->color  = s.tint;
    cb->screen = hlslpp::float4(static_cast<float>(app.width), static_cast<float>(app.height), 0.f, 0.f);
}

void DrawSprite(App& app, const Sprite& s)
{
    UploadSprite(app, s);

    DrawAttribs attribs;
    attribs.NumVertices = 4;
    app.ctx->Draw(attribs);
}

void BeginFrame(App& app)
{
    ITextureView* rtv = app.swapChain->GetCurrentBackBufferRTV();
    app.ctx->SetRenderTargets(1, &rtv, nullptr, RESOURCE_STATE_TRANSITION_MODE_TRANSITION);

    const float clear[4] = {0.08f, 0.09f, 0.12f, 1.f};
    app.ctx->ClearRenderTarget(rtv, clear, RESOURCE_STATE_TRANSITION_MODE_TRANSITION);
}

void RenderFrame(App& app)
{
    if (app.width == 0 || app.height == 0)
        return;   // minimized

    BeginFrame(app);

    app.ctx->SetPipelineState(app.pso);
    app.ctx->CommitShaderResources(app.srb, RESOURCE_STATE_TRANSITION_MODE_TRANSITION);

    for (const Sprite& s : app.sprites)
        DrawSprite(app, s);

    app.swapChain->Present();
}

// ---------------------------------------------------------------------------
// Events and lifetime
// ---------------------------------------------------------------------------

void OnResize(App& app, Uint32 w, Uint32 h)
{
    app.width  = w;
    app.height = h;
    if (w > 0 && h > 0)
        app.swapChain->Resize(w, h);
}

void HandleEvent(App& app, const SDL_Event& e, bool& running)
{
    if (e.type == SDL_EVENT_QUIT)
        running = false;
    else if (e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
        OnResize(app, static_cast<Uint32>(e.window.data1), static_cast<Uint32>(e.window.data2));
}

void PumpEvents(App& app, bool& running)
{
    SDL_Event e;
    while (SDL_PollEvent(&e))
        HandleEvent(app, e, running);
}

void ReleaseGraphics(App& app)
{
    if (app.ctx)
        app.ctx->Flush();

    app.srb.Release();
    app.texture.Release();
    app.cb.Release();
    app.pso.Release();
    app.swapChain.Release();
    app.ctx.Release();
    app.device.Release();
}

bool InitAll(App& app)
{
    return InitWindow(app) && InitDeviceAndSwapChain(app) && InitPipeline(app) &&
           InitTexture(app) && InitBindings(app);
}

void RunLoop(App& app)
{
    bool running = true;
    while (running)
    {
        PumpEvents(app, running);
        AnimateSprites(app, static_cast<float>(SDL_GetTicks()) / 1000.f);
        RenderFrame(app);
    }
}

} // namespace

int main(int, char**)
{
    App app;
    if (InitAll(app))
    {
        InitSprites(app);
        RunLoop(app);
    }

    ReleaseGraphics(app);   // Diligent objects must die before the window
    if (app.window != nullptr)
        SDL_DestroyWindow(app.window);
    SDL_Quit();
    return 0;
}