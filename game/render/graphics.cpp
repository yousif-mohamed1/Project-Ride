#include "render/graphics.hpp"

#include "log.hpp"
#include "render/shaders.gen.hpp"

#define WIDL_EXPLICIT_AGGREGATE_RETURNS  // needed to talk to DirectX with this compiler
#include <initguid.h>
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>

#include <cstddef>
#include <cstring>

static const int FRAMES = 2;  // the card works on one while we prepare the next
static const int SHARP = 4;   // samples for each pixel, for smooth edges
static const int GLARE_SIZES = 6;
static const UINT64 ROOM = 16 << 20;  // bytes for everything that is new in a frame
static const DXGI_FORMAT WIDE = DXGI_FORMAT_R16G16B16A16_FLOAT, DEEP = DXGI_FORMAT_D32_FLOAT,
                         SCREEN = DXGI_FORMAT_R8G8B8A8_UNORM;
enum {
  MOST_PICTURES = 128,
  WORLD_PICTURE = MOST_PICTURES,
  DEPTH_PICTURE,
  FULL_PICTURE,
  GLARE_PICTURE,
  HEAP_SIZE = GLARE_PICTURE + GLARE_SIZES
};
enum { WORLD_TARGET = 3, BIKE_TARGET, GLARE_TARGET, TARGETS = GLARE_TARGET + GLARE_SIZES };

struct FrameNumbers {  // the same as Frame in shaders.hlsl
  float toView[16], toScreen[16], fromScreen[16];
  Vec eye;
  float fogDensity;
  Color fog;
  float mirrorTurn;
  Color sky;
  float clouds;
  Color ground;
  int lampCount;
  Color overhead;
  int night;
  Vec movement;
  int softNight;
  float screen[2];
  float glare;
  float compass;
  float drops, rain, day, lens;
  float seconds, mood, unused[2];
  Lamp lamps[MOST_LAMPS];
};

// One thing that a ray can hit. The same as Thing in shaders.hlsl.
struct Thing {
  unsigned firstCorner;
  int firstPoint;
  unsigned look, copy;
};
static const int MOST_THINGS = 8192, MOST_BANDS = 16;

// The card reads these as plain rows of numbers, so shaders.hlsl must have the same rows. Change both together.
static_assert(sizeof(Look) == 80 && offsetof(Look, opacity) == 32 && offsetof(Look, mirror) == 48 &&
              offsetof(Look, road) == 64);
static_assert(sizeof(Copy) == 64 && offsetof(Copy, color) == 48);
static_assert(sizeof(Lamp) == 64 && offsetof(Lamp, color) == 16 && offsetof(Lamp, along) == 32 &&
              offsetof(Lamp, size) == 48 && offsetof(Lamp, narrow) == 60);
static_assert(sizeof(Vertex) == 32 && offsetof(Vertex, normal) == 12 && offsetof(Vertex, u) == 24);
static_assert(sizeof(FlatPoint) == 44 && offsetof(FlatPoint, halfWidth) == 16 && offsetof(FlatPoint, color) == 28);
static_assert(sizeof(Thing) == 16);
// In a constant buffer three numbers never run over the end of a row of four.
static_assert(offsetof(FrameNumbers, eye) == 192 && offsetof(FrameNumbers, fog) == 208 &&
              offsetof(FrameNumbers, sky) == 224 && offsetof(FrameNumbers, ground) == 240 &&
              offsetof(FrameNumbers, overhead) == 256 && offsetof(FrameNumbers, movement) == 272 &&
              offsetof(FrameNumbers, screen) == 288 && offsetof(FrameNumbers, drops) == 304 &&
              offsetof(FrameNumbers, seconds) == 320 && offsetof(FrameNumbers, lamps) == 336 &&
              sizeof(FrameNumbers) == 336 + 48 * sizeof(Lamp));
enum { SEEN = 1, SHINING = 2, CASTS = 4 };  // SHINING: gives light, so it does not cast a shadow. CASTS: it does

// What the steps of one picture hand on to each other. The addresses are in the memory of the card.
struct Graphics::Frame {
  UINT64 numbers, copies, looks, moving, flats, things = 0, spots = 0, bandCorners = 0;
  unsigned still;  // a copy that does not move, for strips and lines
  bool trace;
  UINT spotCount = 0;
  std::vector<D3D12_RAYTRACING_GEOMETRY_DESC> bands;
};
static const auto RENDER = D3D12_RESOURCE_STATE_RENDER_TARGET, READ = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;

template <class T>
static void drop(T*& thing) {
  if (thing) thing->Release();
  thing = nullptr;
}
#define MAKE(thing) __uuidof(**(&thing)), reinterpret_cast<void**>(&thing)

struct Graphics::Card {
  ID3D12Device* device = nullptr;
  ID3D12CommandQueue* queue = nullptr;
  IDXGISwapChain3* swap = nullptr;
  HANDLE ready = nullptr;
  ID3D12CommandAllocator* memory[FRAMES] = {};
  ID3D12GraphicsCommandList* list = nullptr;
  ID3D12Fence* fence = nullptr;
  HANDLE done = nullptr;
  UINT64 sent = 0, frameSent[FRAMES] = {};
  int frame = 0;
  ID3D12DescriptorHeap *targets = nullptr, *depthHeap = nullptr, *heap = nullptr;
  UINT targetStep = 0, heapStep = 0;
  ID3D12Resource *back[3] = {}, *world = nullptr, *worldPicture = nullptr, *depth = nullptr, *bike = nullptr,
                 *full = nullptr, *glare[GLARE_SIZES] = {};
  ID3D12Resource *room[FRAMES] = {}, *shapes = nullptr, *corners = nullptr, *pictures[MOST_PICTURES] = {};
  char* roomAt[FRAMES] = {};
  UINT64 used = 0;  // bytes of the room of this frame
  ID3D12QueryHeap* clock = nullptr;
  ID3D12Resource* times = nullptr;
  ID3D12RootSignature* root = nullptr;
  // For the rays: a tree of boxes around the triangles of each shape, and one around all copies.
  ID3D12Device5* tracer = nullptr;
  ID3D12GraphicsCommandList4* traceList = nullptr;
  ID3D12Resource *shapeTrees = nullptr, *bandTree = nullptr, *worldTree = nullptr, *work = nullptr;
  std::vector<UINT64> treeAt;  // where the tree of each shape starts
  ID3D12PipelineState *deep = nullptr, *traced[2] = {}, *cloudy = nullptr;
  ID3D12PipelineState *shape[3] = {}, *line[3] = {}, *sky = nullptr, *blur = nullptr, *shrink = nullptr,
                      *grow = nullptr, *finish = nullptr, *flat = nullptr;
  int pictureCount = 0;
  bool lost = false;  // see Graphics::lost
  struct Place {
    unsigned firstCorner, corners;
    int firstPoint;
  };
  std::vector<Place> places;
  std::vector<Vertex> allPoints;
  std::vector<unsigned> allCorners;

  D3D12_CPU_DESCRIPTOR_HANDLE target(int i) {
    auto h = targets->GetCPUDescriptorHandleForHeapStart();
    h.ptr += SIZE_T(i) * targetStep;
    return h;
  }
  D3D12_CPU_DESCRIPTOR_HANDLE slot(int i) {
    auto h = heap->GetCPUDescriptorHandleForHeapStart();
    h.ptr += SIZE_T(i) * heapStep;
    return h;
  }

  // True when Windows says no. While the game runs that means the card is gone, or has no memory left.
  bool failed(HRESULT answer) {
    if (FAILED(answer)) lost = true;
    return FAILED(answer);
  }
  // Where the game can reach this memory, or nullptr when the card is gone.
  void* map(ID3D12Resource* what) {
    void* at = nullptr;
    if (lost || failed(what->Map(0, nullptr, &at))) return nullptr;
    if (!at) lost = true;
    return at;
  }
  void wait(UINT64 value) {
    if (fence->GetCompletedValue() >= value) return;
    fence->SetEventOnCompletion(value, done);
    WaitForSingleObject(done, INFINITE);
  }
  void send() {
    list->Close();
    ID3D12CommandList* lists[] = {list};
    queue->ExecuteCommandLists(1, lists);
    queue->Signal(fence, ++sent);
  }
  void waitForAll() {
    queue->Signal(fence, ++sent);
    wait(sent);
  }

  ID3D12Resource* buffer(UINT64 size, D3D12_HEAP_TYPE type) {
    D3D12_HEAP_PROPERTIES where = {type, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN, 0, 0};
    D3D12_RESOURCE_DESC what = {
        D3D12_RESOURCE_DIMENSION_BUFFER, 0, size, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR,
        D3D12_RESOURCE_FLAG_NONE};
    const auto state =
        type == D3D12_HEAP_TYPE_UPLOAD ? D3D12_RESOURCE_STATE_GENERIC_READ : D3D12_RESOURCE_STATE_COPY_DEST;
    ID3D12Resource* result = nullptr;
    failed(device->CreateCommittedResource(&where, D3D12_HEAP_FLAG_NONE, &what,
                                           type == D3D12_HEAP_TYPE_DEFAULT ? D3D12_RESOURCE_STATE_COMMON : state,
                                           nullptr, MAKE(result)));
    return result;
  }
  // A buffer that the card itself writes.
  ID3D12Resource* own(UINT64 size, D3D12_RESOURCE_STATES state) {
    D3D12_HEAP_PROPERTIES where = {D3D12_HEAP_TYPE_DEFAULT, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN,
                                   0, 0};
    D3D12_RESOURCE_DESC what = {D3D12_RESOURCE_DIMENSION_BUFFER,
                                0,
                                size,
                                1,
                                1,
                                1,
                                DXGI_FORMAT_UNKNOWN,
                                {1, 0},
                                D3D12_TEXTURE_LAYOUT_ROW_MAJOR,
                                D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS};
    ID3D12Resource* result = nullptr;
    failed(device->CreateCommittedResource(&where, D3D12_HEAP_FLAG_NONE, &what, state, nullptr, MAKE(result)));
    return result;
  }
  D3D12_RAYTRACING_GEOMETRY_DESC triangles(UINT64 pointsAt, UINT points, UINT64 cornersAt, UINT corners) {
    D3D12_RAYTRACING_GEOMETRY_DESC d = {};
    d.Type = D3D12_RAYTRACING_GEOMETRY_TYPE_TRIANGLES;
    d.Flags = D3D12_RAYTRACING_GEOMETRY_FLAG_OPAQUE;
    d.Triangles.VertexBuffer = {pointsAt, sizeof(Vertex)};
    d.Triangles.VertexCount = points;
    d.Triangles.VertexFormat = DXGI_FORMAT_R32G32B32_FLOAT;
    d.Triangles.IndexBuffer = cornersAt;
    d.Triangles.IndexCount = corners;
    d.Triangles.IndexFormat = DXGI_FORMAT_R32_UINT;
    return d;
  }
  static D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS shapeTree(const D3D12_RAYTRACING_GEOMETRY_DESC* what,
                                                                        UINT count, bool still) {
    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS in = {};
    in.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
    in.Flags = still ? D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE
                     : D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_BUILD;
    in.NumDescs = count;
    in.pGeometryDescs = what;
    return in;
  }
  static D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS copyTree(UINT64 copiesAt, UINT count) {
    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS in = {};
    in.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
    in.Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE;
    in.NumDescs = count;
    in.InstanceDescs = copiesAt;
    return in;
  }
  D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO treeRoom(
      const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS& in) {
    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO info = {};
    tracer->GetRaytracingAccelerationStructurePrebuildInfo(&in, &info);
    return info;
  }
  // Builds a tree and waits until it is there, before the next thing uses it.
  void growTree(const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS& in, UINT64 to) {
    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC d = {to, in, 0, work->GetGPUVirtualAddress()};
    traceList->BuildRaytracingAccelerationStructure(&d, 0, nullptr);
    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
    list->ResourceBarrier(1, &barrier);
  }
  ID3D12Resource* picture(int width, int height, int levels, DXGI_FORMAT format, int samples,
                          D3D12_RESOURCE_FLAGS flags, D3D12_RESOURCE_STATES state) {
    D3D12_HEAP_PROPERTIES where = {D3D12_HEAP_TYPE_DEFAULT, D3D12_CPU_PAGE_PROPERTY_UNKNOWN, D3D12_MEMORY_POOL_UNKNOWN,
                                   0, 0};
    D3D12_RESOURCE_DESC what = {D3D12_RESOURCE_DIMENSION_TEXTURE2D,
                                0,
                                UINT64(width),
                                UINT(height),
                                1,
                                UINT16(levels),
                                format,
                                {UINT(samples), 0},
                                D3D12_TEXTURE_LAYOUT_UNKNOWN,
                                flags};
    D3D12_CLEAR_VALUE clear = {};
    clear.Format = format;
    if (flags & D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL) {
      what.Format = DXGI_FORMAT_R32_TYPELESS;
      clear.DepthStencil.Depth = 1;
    } else
      clear.Color[3] = 1;
    ID3D12Resource* result = nullptr;
    failed(device->CreateCommittedResource(&where, D3D12_HEAP_FLAG_NONE, &what, state, flags ? &clear : nullptr,
                                           MAKE(result)));
    return result;
  }
  void change(ID3D12Resource* what, D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to) {
    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Transition = {what, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, from, to};
    list->ResourceBarrier(1, &barrier);
  }

  // Puts something new into the memory of this frame, and says where the card finds it.
  UINT64 put(const void* data, size_t size) {
    used = (used + 255) & ~UINT64(255);
    const UINT64 at = used;
    if (at + size > ROOM) return UINT64(0);
    if (size) memcpy(roomAt[frame] + at, data, size);
    used += size;
    return room[frame]->GetGPUVirtualAddress() + at;
  }
  // Draw in shaders.hlsl.
  void constants(unsigned firstCopy, unsigned look, float x = 0, float y = 0, float z = 0) {
    struct {
      unsigned a, b;
      float n[4];
    } values = {firstCopy, look, {x, y, z, 0}};
    static_assert(sizeof values == 6 * 4);
    list->SetGraphicsRoot32BitConstants(0, 6, &values, 0);
  }
  void size(int w, int h) {
    const D3D12_VIEWPORT view = {0, 0, float(w), float(h), 0, 1};
    const D3D12_RECT rect = {0, 0, w, h};
    list->RSSetViewports(1, &view);
    list->RSSetScissorRects(1, &rect);
  }
  // One triangle over the whole picture.
  void cover(ID3D12PipelineState* pipeline) {
    list->SetPipelineState(pipeline);
    list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    list->DrawInstanced(3, 1, 0, 0);
  }
  // Four samples for each pixel become one.
  void smooth(ID3D12Resource* from, ID3D12Resource* to) {
    change(from, RENDER, D3D12_RESOURCE_STATE_RESOLVE_SOURCE);
    change(to, READ, D3D12_RESOURCE_STATE_RESOLVE_DEST);
    list->ResolveSubresource(to, 0, from, 0, WIDE);
    change(to, D3D12_RESOURCE_STATE_RESOLVE_DEST, READ);
    change(from, D3D12_RESOURCE_STATE_RESOLVE_SOURCE, RENDER);
  }

  void freeScreen() {
    for (auto& b : back) drop(b);
    drop(world);
    drop(worldPicture);
    drop(depth);
    drop(bike);
    drop(full);
    for (auto& g : glare) drop(g);
  }
  void makeScreen(int width, int height) {
    for (int i = 0; i < 3; i++) {
      if (failed(swap->GetBuffer(UINT(i), MAKE(back[i])))) return;
      device->CreateRenderTargetView(back[i], nullptr, target(i));
    }
    const auto paint = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    world = picture(width, height, 1, WIDE, SHARP, paint, D3D12_RESOURCE_STATE_RENDER_TARGET);
    bike = picture(width, height, 1, WIDE, SHARP, paint, D3D12_RESOURCE_STATE_RENDER_TARGET);
    worldPicture =
        picture(width, height, 1, WIDE, 1, D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    full = picture(width, height, 1, WIDE, 1, D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    depth = picture(width, height, 1, DEEP, SHARP, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL,
                    D3D12_RESOURCE_STATE_DEPTH_WRITE);
    if (lost) return;
    device->CreateRenderTargetView(world, nullptr, target(WORLD_TARGET));
    device->CreateRenderTargetView(bike, nullptr, target(BIKE_TARGET));
    device->CreateShaderResourceView(worldPicture, nullptr, slot(WORLD_PICTURE));
    device->CreateShaderResourceView(full, nullptr, slot(FULL_PICTURE));
    D3D12_DEPTH_STENCIL_VIEW_DESC deep = {};
    deep.Format = DEEP;
    deep.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DMS;
    device->CreateDepthStencilView(depth, &deep, depthHeap->GetCPUDescriptorHandleForHeapStart());
    D3D12_SHADER_RESOURCE_VIEW_DESC read = {};
    read.Format = DXGI_FORMAT_R32_FLOAT;
    read.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DMS;
    read.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    device->CreateShaderResourceView(depth, &read, slot(DEPTH_PICTURE));
    for (int i = 0; i < GLARE_SIZES; i++) {
      glare[i] = picture(std::max(1, width >> (i + 1)), std::max(1, height >> (i + 1)), 1, WIDE, 1, paint,
                         D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
      if (lost) return;
      device->CreateRenderTargetView(glare[i], nullptr, target(GLARE_TARGET + i));
      device->CreateShaderResourceView(glare[i], nullptr, slot(GLARE_PICTURE + i));
    }
  }

  // Copies pixels to the card. levels: the picture, and then its smaller sizes. before: how the card used it until now.
  void fill(ID3D12Resource* what, const std::vector<const void*>& levels, D3D12_RESOURCE_STATES before) {
    if (lost) return;
    const D3D12_RESOURCE_DESC about = what->GetDesc();
    const UINT count = UINT(levels.size());
    std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> places(count);
    std::vector<UINT> rows(count);
    std::vector<UINT64> sizes(count);
    UINT64 total = 0;
    device->GetCopyableFootprints(&about, 0, count, 0, places.data(), rows.data(), sizes.data(), &total);
    ID3D12Resource* from = buffer(total, D3D12_HEAP_TYPE_UPLOAD);
    char* at = static_cast<char*>(map(from));
    if (!at) return;
    for (UINT i = 0; i < count; i++) {
      for (UINT row = 0; row < rows[i]; row++) {
        memcpy(at + places[i].Offset + row * places[i].Footprint.RowPitch,
               static_cast<const char*>(levels[i]) + row * sizes[i], sizes[i]);
      }
    }
    from->Unmap(0, nullptr);
    waitForAll();
    memory[frame]->Reset();
    list->Reset(memory[frame], nullptr);
    if (before != D3D12_RESOURCE_STATE_COPY_DEST) change(what, before, D3D12_RESOURCE_STATE_COPY_DEST);
    for (UINT i = 0; i < count; i++) {
      D3D12_TEXTURE_COPY_LOCATION to = {}, source = {};
      to.pResource = what;
      to.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
      to.SubresourceIndex = i;
      source.pResource = from;
      source.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
      source.PlacedFootprint = places[i];
      list->CopyTextureRegion(&to, 0, 0, 0, &source, nullptr);
    }
    change(what, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    send();
    wait(sent);
    drop(from);
  }

  bool pipelines() {
    if (FAILED(device->CreateRootSignature(0, shapeVertex, sizeof shapeVertex, MAKE(root)))) return false;
    static const D3D12_INPUT_ELEMENT_DESC POINTS[] = {
        {"AT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"UV", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0}};
    static const D3D12_INPUT_ELEMENT_DESC FLATS[] = {
        {"AT", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"UV", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"SIZE", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 16, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"ROUND", 0, DXGI_FORMAT_R32_FLOAT, 0, 24, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 28, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0}};
    enum Kind { SHAPES, LINES, FULL, FLAT };
    const auto make = [&](D3D12_SHADER_BYTECODE vertex, D3D12_SHADER_BYTECODE pixel, Kind kind, Blend blend,
                          DXGI_FORMAT format, int samples, bool depthTest) {
      D3D12_GRAPHICS_PIPELINE_STATE_DESC d = {};
      d.pRootSignature = root;
      d.VS = vertex;
      d.PS = pixel;
      auto& b = d.BlendState.RenderTarget[0];
      b.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
      if (blend != Blend::Solid) {
        b.BlendEnable = TRUE;
        b.SrcBlend = blend == Blend::Glass ? D3D12_BLEND_SRC_ALPHA : D3D12_BLEND_ONE;
        b.DestBlend = blend == Blend::Glass ? D3D12_BLEND_INV_SRC_ALPHA : D3D12_BLEND_ONE;
        b.BlendOp = b.BlendOpAlpha = D3D12_BLEND_OP_ADD;
        b.SrcBlendAlpha = D3D12_BLEND_ZERO;
        b.DestBlendAlpha = D3D12_BLEND_ONE;  // keeps the drift that is there
      }
      d.SampleMask = ~0u;
      d.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
      d.RasterizerState.CullMode = kind == SHAPES ? D3D12_CULL_MODE_BACK : D3D12_CULL_MODE_NONE;
      d.RasterizerState.FrontCounterClockwise = TRUE;
      d.RasterizerState.DepthClipEnable = TRUE;
      d.RasterizerState.MultisampleEnable = samples > 1;
      d.DepthStencilState.DepthEnable = depthTest;
      d.DepthStencilState.DepthWriteMask =
          blend == Blend::Solid && kind == SHAPES ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
      d.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
      if (kind == SHAPES || kind == LINES) d.InputLayout = {POINTS, std::size(POINTS)};
      if (kind == FLAT) d.InputLayout = {FLATS, std::size(FLATS)};
      d.PrimitiveTopologyType =
          kind == LINES ? D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE : D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
      d.NumRenderTargets = pixel.pShaderBytecode ? 1 : 0;
      d.RTVFormats[0] = pixel.pShaderBytecode ? format : DXGI_FORMAT_UNKNOWN;
      d.DSVFormat = depthTest ? DEEP : DXGI_FORMAT_UNKNOWN;
      d.SampleDesc.Count = UINT(samples);
      ID3D12PipelineState* result = nullptr;
      device->CreateGraphicsPipelineState(&d, MAKE(result));
      return result;
    };
#define CODE(name) \
  D3D12_SHADER_BYTECODE { name, sizeof name }
    for (int i = 0; i < 3; i++) {
      const auto pixel = i == int(Blend::Added) ? CODE(addedPixel) : CODE(shapePixel);
      shape[i] = make(CODE(shapeVertex), pixel, SHAPES, Blend(i), WIDE, SHARP, true);
      line[i] = make(CODE(shapeVertex), pixel, LINES, Blend(i), WIDE, SHARP, true);
      if (!shape[i] || !line[i]) return false;
    }
    if (tracer) {
      deep = make(CODE(shapeVertex), {}, SHAPES, Blend::Solid, WIDE, SHARP, true);
      for (int i = 0; i < 2; i++)
        traced[i] = make(CODE(shapeVertex), CODE(tracedPixel), SHAPES, Blend(i), WIDE, SHARP, true);
      cloudy = make(CODE(fullVertex), CODE(tracedSky), FULL, Blend::Solid, WIDE, SHARP, true);
      if (!deep || !traced[0] || !traced[1] || !cloudy) drop(tracer);
    }
    sky = make(CODE(fullVertex), CODE(skyPixel), FULL, Blend::Solid, WIDE, SHARP, true);
    blur = make(CODE(fullVertex), CODE(blurPixel), FULL, Blend::Solid, WIDE, SHARP, false);
    shrink = make(CODE(fullVertex), CODE(shrinkPixel), FULL, Blend::Solid, WIDE, 1, false);
    grow = make(CODE(fullVertex), CODE(growPixel), FULL, Blend::Added, WIDE, 1, false);
    finish = make(CODE(fullVertex), CODE(finishPixel), FULL, Blend::Solid, SCREEN, 1, false);
    flat = make(CODE(flatVertex), CODE(flatPixel), FLAT, Blend::Glass, SCREEN, 1, false);
    return sky && blur && shrink && grow && finish && flat;
  }
};

bool Graphics::open(void* window, int w, int h) {
  width = std::max(w, 8);
  height = std::max(h, 8);
  card = new Card;
  Card& c = *card;
  IDXGIFactory6* factory = nullptr;
  if (FAILED(CreateDXGIFactory2(0, MAKE(factory)))) return false;
  IDXGIAdapter1* fast = nullptr;  // the RTX card, not the built-in one
  factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, MAKE(fast));
  DXGI_ADAPTER_DESC1 about = {};
  if (fast) fast->GetDesc1(&about);
  logLine("Graphics card: %ls", about.Description);
  if (FAILED(D3D12CreateDevice(fast, D3D_FEATURE_LEVEL_12_0, MAKE(c.device)))) return false;
  D3D12_COMMAND_QUEUE_DESC queue = {};
  c.device->CreateCommandQueue(&queue, MAKE(c.queue));
  DXGI_SWAP_CHAIN_DESC1 chain = {};
  chain.Width = UINT(width);
  chain.Height = UINT(height);
  chain.Format = SCREEN;
  chain.SampleDesc.Count = 1;
  chain.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  chain.BufferCount = 3;
  chain.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
  chain.Flags = DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;  // the keys reach the screen as soon as they can
  IDXGISwapChain1* first = nullptr;
  if (FAILED(factory->CreateSwapChainForHwnd(c.queue, HWND(window), &chain, nullptr, nullptr, &first))) return false;
  factory->MakeWindowAssociation(HWND(window), DXGI_MWA_NO_ALT_ENTER);
  if (FAILED(first->QueryInterface(MAKE(c.swap)))) return false;
  drop(first);
  drop(fast);
  drop(factory);
  c.swap->SetMaximumFrameLatency(1);
  c.ready = c.swap->GetFrameLatencyWaitableObject();

  D3D12_DESCRIPTOR_HEAP_DESC heap = {D3D12_DESCRIPTOR_HEAP_TYPE_RTV, TARGETS, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0};
  c.device->CreateDescriptorHeap(&heap, MAKE(c.targets));
  heap = {D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 1, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0};
  c.device->CreateDescriptorHeap(&heap, MAKE(c.depthHeap));
  heap = {D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, HEAP_SIZE, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0};
  c.device->CreateDescriptorHeap(&heap, MAKE(c.heap));
  c.targetStep = c.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
  c.heapStep = c.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

  c.device->CreateFence(0, D3D12_FENCE_FLAG_NONE, MAKE(c.fence));
  c.done = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  for (int i = 0; i < FRAMES; i++) {
    c.device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, MAKE(c.memory[i]));
    c.room[i] = c.buffer(ROOM, D3D12_HEAP_TYPE_UPLOAD);
    c.roomAt[i] = static_cast<char*>(c.map(c.room[i]));
  }
  if (c.lost) return false;
  c.device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, c.memory[0], nullptr, MAKE(c.list));
  c.list->Close();
  D3D12_FEATURE_DATA_D3D12_OPTIONS5 can = {};
  c.device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &can, sizeof can);
  // Without a real card Windows draws with the processor. It may say that it traces rays, but far too slowly.
  // On a PC without any card that driver does not always carry the flag, so its own numbers count too.
  const bool byProcessor =
      (about.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) || (about.VendorId == 0x1414 && about.DeviceId == 0x8c);
  if (!byProcessor && can.RaytracingTier >= D3D12_RAYTRACING_TIER_1_1 &&
      SUCCEEDED(c.list->QueryInterface(MAKE(c.traceList))))
    c.device->QueryInterface(MAKE(c.tracer));
  D3D12_QUERY_HEAP_DESC clock = {D3D12_QUERY_HEAP_TYPE_TIMESTAMP, 2 * FRAMES, 0};
  c.device->CreateQueryHeap(&clock, MAKE(c.clock));
  c.times = c.buffer(2 * FRAMES * sizeof(UINT64), D3D12_HEAP_TYPE_READBACK);
  c.makeScreen(width, height);
  if (c.lost || !c.pipelines()) return false;
  canTrace = rays = c.tracer != nullptr;
  return true;
}

bool Graphics::lost() const { return card && card->lost; }

void Graphics::loseCard() {
  ID3D12Device5* device = nullptr;
  if (SUCCEEDED(card->device->QueryInterface(MAKE(device)))) device->RemoveDevice();
  drop(device);
}

void Graphics::resize(int w, int h) {
  if (!card || card->lost || w < 8 || h < 8 || (w == width && h == height)) return;
  width = w;
  height = h;
  card->waitForAll();
  card->freeScreen();
  if (!card->failed(
          card->swap->ResizeBuffers(3, UINT(w), UINT(h), SCREEN, DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT)))
    card->makeScreen(w, h);
}

void Graphics::close() {
  if (card && card->fence && !card->lost) card->waitForAll();  // Windows takes back the rest
}

int Graphics::addShape(const Shape& shape) {
  card->places.push_back(
      {unsigned(card->allCorners.size()), unsigned(shape.corners.size()), int(card->allPoints.size())});
  card->allPoints.insert(card->allPoints.end(), shape.points.begin(), shape.points.end());
  card->allCorners.insert(card->allCorners.end(), shape.corners.begin(), shape.corners.end());
  return int(card->places.size()) - 1;
}

int Graphics::addPicture(int w, int h, const unsigned char* pixels, bool screenColors, bool smaller) {
  std::vector<std::vector<unsigned char>> levels = {{pixels, pixels + 4 * w * h}};
  int across = w, down = h;
  while (smaller && (across > 1 || down > 1)) {
    const auto& big = levels.back();
    const int a = std::max(1, across / 2), d = std::max(1, down / 2);
    std::vector<unsigned char> small(size_t(4 * a * d));
    for (int y = 0; y < d; y++)
      for (int x = 0; x < a; x++)
        for (int i = 0; i < 4; i++) {
          const auto at = [&](int px, int py) {
            return int(big[size_t(4 * (std::min(py, down - 1) * across + std::min(px, across - 1)) + i)]);
          };
          small[size_t(4 * (y * a + x) + i)] = static_cast<unsigned char>(
              (at(2 * x, 2 * y) + at(2 * x + 1, 2 * y) + at(2 * x, 2 * y + 1) + at(2 * x + 1, 2 * y + 1) + 2) / 4);
        }
    levels.push_back(std::move(small));
    across = a;
    down = d;
  }
  const int slot = card->pictureCount++;
  auto*& p = card->pictures[slot];
  p = card->picture(w, h, int(levels.size()),
                    screenColors ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM, 1,
                    D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST);
  std::vector<const void*> data;
  for (const auto& level : levels) data.push_back(level.data());
  card->fill(p, data, D3D12_RESOURCE_STATE_COPY_DEST);
  card->device->CreateShaderResourceView(p, nullptr, card->slot(slot));
  return slot;
}

void Graphics::changePicture(int slot, int w, int h, const unsigned char* pixels) {
  if (card->lost) return;
  card->waitForAll();
  auto*& p = card->pictures[slot];
  drop(p);
  p = card->picture(w, h, 1, DXGI_FORMAT_R8G8B8A8_UNORM, 1, D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST);
  card->fill(p, {pixels}, D3D12_RESOURCE_STATE_COPY_DEST);
  card->device->CreateShaderResourceView(p, nullptr, card->slot(slot));
}

int Graphics::addLight(int w, int h, const std::vector<std::vector<float>>& levels) {
  const int slot = card->pictureCount++;
  auto*& p = card->pictures[slot];
  p = card->picture(w, h, int(levels.size()), DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D12_RESOURCE_FLAG_NONE,
                    D3D12_RESOURCE_STATE_COPY_DEST);
  std::vector<const void*> data;
  for (const auto& level : levels) data.push_back(level.data());
  card->fill(p, data, D3D12_RESOURCE_STATE_COPY_DEST);
  card->device->CreateShaderResourceView(p, nullptr, card->slot(slot));
  return slot;
}

void Graphics::load() {
  Card& c = *card;
  const UINT64 points = c.allPoints.size() * sizeof(Vertex), corners = c.allCorners.size() * sizeof(unsigned);
  ID3D12Resource* from = c.buffer(points + corners, D3D12_HEAP_TYPE_UPLOAD);
  char* at = static_cast<char*>(c.map(from));
  if (!at) return;
  memcpy(at, c.allPoints.data(), points);
  memcpy(at + points, c.allCorners.data(), corners);
  from->Unmap(0, nullptr);
  c.shapes = c.buffer(points, D3D12_HEAP_TYPE_DEFAULT);
  c.corners = c.buffer(corners, D3D12_HEAP_TYPE_DEFAULT);
  if (c.lost) return;
  c.waitForAll();
  c.memory[c.frame]->Reset();
  c.list->Reset(c.memory[c.frame], nullptr);
  c.list->CopyBufferRegion(c.shapes, 0, from, 0, points);
  c.list->CopyBufferRegion(c.corners, 0, from, points, corners);
  c.change(c.shapes, D3D12_RESOURCE_STATE_COPY_DEST,
           D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE |
               D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
  c.change(c.corners, D3D12_RESOURCE_STATE_COPY_DEST,
           D3D12_RESOURCE_STATE_INDEX_BUFFER | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE |
               D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
  if (c.tracer) growTrees();
  c.send();
  c.wait(c.sent);
  drop(from);
}

// A tree of boxes for every shape. They never change, so this happens once, while loading.
void Graphics::growTrees() {
  Card& c = *card;
  const auto what = [&](size_t i) {
    const auto& p = c.places[i];
    const size_t end = i + 1 < c.places.size() ? size_t(c.places[i + 1].firstPoint) : c.allPoints.size();
    return c.triangles(c.shapes->GetGPUVirtualAddress() + UINT64(p.firstPoint) * sizeof(Vertex),
                       UINT(end) - UINT(p.firstPoint),
                       c.corners->GetGPUVirtualAddress() + UINT64(p.firstCorner) * sizeof(unsigned), p.corners);
  };
  UINT64 total = 0, most = 0;
  const auto count = [&](const D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO& info) {
    most = std::max(most, info.ScratchDataSizeInBytes);
    return info.ResultDataMaxSizeInBytes;
  };
  for (size_t i = 0; i < c.places.size(); i++) {
    const auto shape = what(i);
    c.treeAt.push_back(total);
    total += (count(c.treeRoom(Card::shapeTree(&shape, 1, true))) + 255) & ~UINT64(255);
  }
  // Room for the bands along the road (every frame new) and for all copies.
  std::vector<D3D12_RAYTRACING_GEOMETRY_DESC> bands(MOST_BANDS, c.triangles(0, 65536, 0, 3 * 8192));
  const UINT64 bandSize = count(c.treeRoom(Card::shapeTree(bands.data(), UINT(bands.size()), false))),
               worldSize = count(c.treeRoom(Card::copyTree(0, MOST_THINGS)));
  const auto TREE = D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE;
  c.shapeTrees = c.own(total, TREE);
  c.bandTree = c.own(bandSize, TREE);
  c.worldTree = c.own(worldSize, TREE);
  c.work = c.own(most, D3D12_RESOURCE_STATE_COMMON);
  if (c.lost) return;
  c.change(c.work, D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
  for (size_t i = 0; i < c.places.size(); i++) {
    const auto shape = what(i);
    c.treeAt[i] += c.shapeTrees->GetGPUVirtualAddress();
    c.growTree(Card::shapeTree(&shape, 1, true), c.treeAt[i]);
  }
}

void Graphics::draw(Layer layer, Blend blend, int shape, int look, const std::vector<Copy>& many) {
  if (many.empty()) return;
  parts.push_back({layer, blend, 0, shape, look, unsigned(copies.size()), unsigned(many.size()), 0});
  copies.insert(copies.end(), many.begin(), many.end());
}
void Graphics::draw(Layer layer, Blend blend, int shape, int look, const Copy& copy) {
  parts.push_back({layer, blend, 0, shape, look, unsigned(copies.size()), 1, 0});
  copies.push_back(copy);
}
void Graphics::strip(Layer layer, Blend blend, int look, const std::vector<Vertex>& points) {
  parts.push_back({layer, blend, 1, 0, look, unsigned(moving.size()), unsigned(points.size()), 0});
  moving.insert(moving.end(), points.begin(), points.end());
}
void Graphics::lines(Layer layer, Blend blend, int look, const std::vector<Vertex>& points) {
  parts.push_back({layer, blend, 2, 0, look, unsigned(moving.size()), unsigned(points.size()), 0});
  moving.insert(moving.end(), points.begin(), points.end());
}
void Graphics::flat(int picture, const std::vector<FlatPoint>& points) {
  letters = picture;
  flats.insert(flats.end(), points.begin(), points.end());
}

void Graphics::show(const Scenery& s, std::vector<unsigned char>* save) {
  if (!card->lost) paint(s, save);
  parts.clear();
  copies.clear();
  moving.clear();
  flats.clear();
}

void Graphics::paint(const Scenery& s, std::vector<unsigned char>* save) {
  Card& c = *card;
  WaitForSingleObjectEx(c.ready, 100, TRUE);
  c.frame = (c.frame + 1) % FRAMES;
  c.wait(c.frameSent[c.frame]);
  if (c.frameSent[c.frame]) {
    UINT64 perSecond = 1;
    const auto* times = static_cast<const UINT64*>(c.map(c.times));
    if (!times) return;
    c.queue->GetTimestampFrequency(&perSecond);
    graphicsTime = float(times[2 * c.frame + 1] - times[2 * c.frame]) * 1000 / float(perSecond);
    c.times->Unmap(0, nullptr);
  }

  Frame f = handOver(s);
  if (f.trace) handOverForRays(f);
  begin(f);
  paintWorld(f);
  paintBike(f);
  paintGlare();
  const int screen = int(c.swap->GetCurrentBackBufferIndex());
  paintScreen(f, screen);

  ID3D12Resource* copied = nullptr;
  const UINT row = (UINT(width) * 4 + 255) & ~255u;
  if (save) {
    copied = c.buffer(UINT64(row) * UINT64(height), D3D12_HEAP_TYPE_READBACK);
    if (!copied) return;
    c.change(c.back[screen], RENDER, D3D12_RESOURCE_STATE_COPY_SOURCE);
    D3D12_TEXTURE_COPY_LOCATION from = {}, into = {};
    from.pResource = c.back[screen];
    from.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    into.pResource = copied;
    into.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    into.PlacedFootprint.Footprint = {SCREEN, UINT(width), UINT(height), 1, row};
    c.list->CopyTextureRegion(&into, 0, 0, 0, &from, nullptr);
    c.change(c.back[screen], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_PRESENT);
  } else
    c.change(c.back[screen], RENDER, D3D12_RESOURCE_STATE_PRESENT);
  c.list->EndQuery(c.clock, D3D12_QUERY_TYPE_TIMESTAMP, UINT(2 * c.frame + 1));
  c.list->ResolveQueryData(c.clock, D3D12_QUERY_TYPE_TIMESTAMP, UINT(2 * c.frame), 2, c.times,
                           UINT64(2 * c.frame) * sizeof(UINT64));
  c.send();
  c.frameSent[c.frame] = c.sent;
  if (save) {
    c.wait(c.sent);
    const auto* pixels = static_cast<const unsigned char*>(c.map(copied));
    if (!pixels) return;
    save->resize(size_t(width * height * 4));
    for (int y = 0; y < height; y++) memcpy(save->data() + y * width * 4, pixels + size_t(y) * row, size_t(width * 4));
    copied->Unmap(0, nullptr);
    drop(copied);
  }
  c.failed(c.swap->Present(1, 0));
}

static FrameNumbers numbersFor(const Scenery& s, int width, int height) {
  FrameNumbers f = {};
  const Move& m = s.camera.place;
  const float up = 1 / std::tan(s.camera.angle * 3.14159265f / 360), across = up * float(height) / float(width),
              near_ = 0.1f, far_ = 700;
  const float a = far_ / (near_ - far_), b = near_ * a;
  const float toView[16] = {m.x.x, m.x.y, m.x.z, -dot(m.x, m.at), m.y.x, m.y.y, m.y.z, -dot(m.y, m.at),
                            m.z.x, m.z.y, m.z.z, -dot(m.z, m.at), 0,     0,     0,     1};
  const float toScreen[16] = {across, 0, 0, 0, 0, up, 0, 0, 0, 0, a, b, 0, 0, -1, 0};
  const float fromScreen[16] = {1 / across, 0, 0, 0, 0, 1 / up, 0, 0, 0, 0, 0, -1, 0, 0, 1 / b, a / b};
  memcpy(f.toView, toView, sizeof toView);
  memcpy(f.toScreen, toScreen, sizeof toScreen);
  memcpy(f.fromScreen, fromScreen, sizeof fromScreen);
  f.eye = m.at;
  f.fogDensity = s.fogDensity;
  f.fog = s.fog;
  f.mirrorTurn = s.mirrorTurn;
  f.sky = s.sky;
  f.ground = s.ground;
  f.overhead = s.overhead;
  f.night = s.night;
  f.softNight = s.softNight;
  f.movement = {dot(m.x, s.blur), dot(m.y, s.blur), dot(m.z, s.blur)};
  f.screen[0] = float(width);
  f.screen[1] = float(height);
  f.glare = s.glare;
  f.compass = s.compass;
  f.lampCount = s.lampCount;
  // Worked out here, because the card counts too roughly for a long ride.
  f.clouds = float(s.time * 0.004);
  f.rain = s.rain;
  f.day = s.day;
  f.mood = s.mood;
  f.lens = s.lens;
  f.seconds = float(std::fmod(s.time, 1000.0));
  f.drops = float(std::fmod(s.time * 1.7, 1.0));
  memcpy(f.lamps, s.lamps, sizeof f.lamps);
  return f;
}

// Everything that is new this frame goes into one block of memory.
Graphics::Frame Graphics::handOver(const Scenery& s) {
  Card& c = *card;
  c.used = 0;
  Frame f;
  f.trace = rays && c.work;
  f.still = unsigned(copies.size());
  copies.push_back(Copy{});
  const FrameNumbers numbers = numbersFor(s, width, height);
  f.numbers = c.put(&numbers, sizeof numbers);
  f.copies = c.put(copies.data(), copies.size() * sizeof(Copy));
  f.looks = c.put(looks.data(), looks.size() * sizeof(Look));
  f.moving = c.put(moving.data(), moving.size() * sizeof(Vertex));
  f.flats = c.put(flats.data(), flats.size() * sizeof(FlatPoint));
  return f;
}

// Everything solid, for the rays: where it is, and where to find its triangles and its look.
void Graphics::handOverForRays(Frame& f) {
  Card& c = *card;
  std::vector<Thing> things;
  std::vector<D3D12_RAYTRACING_INSTANCE_DESC> spots;
  std::vector<unsigned> bandCorners;
  const auto spot = [&](const Copy& copy, UINT64 tree, int mask) {
    D3D12_RAYTRACING_INSTANCE_DESC d = {};
    memcpy(d.Transform, copy.x, sizeof d.Transform);
    d.InstanceID = UINT(things.size()) & 0xFFFFFF;
    d.InstanceMask = UINT(mask);
    d.AccelerationStructure = tree;
    spots.push_back(d);
  };
  for (const Part& p : parts) {
    if (p.blend != Blend::Solid || p.kind || p.layer == Layer::Painted) continue;
    const auto& place = c.places[size_t(p.shape)];
    if (static bool told = false; !told && things.size() + p.count > MOST_THINGS - 64) {
      told = true;
      logLine("Too many things in one picture: some are missing");
    }
    for (unsigned i = 0; i < p.count && things.size() < MOST_THINGS - 64; i++) {
      spot(copies[p.first + i], c.treeAt[size_t(p.shape)],
           looks[size_t(p.look)].plain  ? SHINING
           : looks[size_t(p.look)].flat ? SEEN
                                        : SEEN | CASTS);
      things.push_back({place.firstCorner, place.firstPoint, unsigned(p.look), p.first + i});
    }
  }
  spot(copies.back(), c.bandTree->GetGPUVirtualAddress(), SEEN | CASTS);
  std::vector<unsigned> starts;
  for (const Part& p : parts) {
    if (p.blend != Blend::Solid || p.kind != 1 || starts.size() == MOST_BANDS) continue;
    starts.push_back(unsigned(bandCorners.size()));
    things.push_back({starts.back(), -1, unsigned(p.look), f.still});
    for (unsigned i = p.first; i + 2 < p.first + p.count; i++) {
      const bool odd = (i - p.first) & 1;  // every second triangle of a band turns the other way
      bandCorners.insert(bandCorners.end(), {i, i + 1 + odd, i + 2 - odd});
    }
  }
  f.bandCorners = c.put(bandCorners.data(), bandCorners.size() * sizeof(unsigned));
  for (size_t i = 0; i < starts.size(); i++) {
    const size_t end = i + 1 < starts.size() ? starts[i + 1] : bandCorners.size();
    f.bands.push_back(c.triangles(f.moving, UINT(moving.size()), f.bandCorners + starts[i] * sizeof(unsigned),
                                  UINT(end - starts[i])));
  }
  f.things = c.put(things.data(), things.size() * sizeof(Thing));
  f.spots = c.put(spots.data(), spots.size() * sizeof(D3D12_RAYTRACING_INSTANCE_DESC));
  f.spotCount = UINT(spots.size());
}

// Starts the list of work for the card, and tells it where everything is.
void Graphics::begin(const Frame& f) {
  Card& c = *card;
  c.memory[c.frame]->Reset();
  c.list->Reset(c.memory[c.frame], nullptr);
  c.list->EndQuery(c.clock, D3D12_QUERY_TYPE_TIMESTAMP, UINT(2 * c.frame));
  c.list->SetDescriptorHeaps(1, &c.heap);
  c.list->SetGraphicsRootSignature(c.root);
  auto table = c.heap->GetGPUDescriptorHandleForHeapStart();
  c.list->SetGraphicsRootConstantBufferView(1, f.numbers);
  c.list->SetGraphicsRootShaderResourceView(2, f.copies);
  c.list->SetGraphicsRootShaderResourceView(3, f.looks);
  c.list->SetGraphicsRootDescriptorTable(4, table);
  table.ptr += UINT64(DEPTH_PICTURE) * c.heapStep;
  c.list->SetGraphicsRootDescriptorTable(5, table);

  if (f.trace) {
    c.growTree(Card::shapeTree(f.bands.data(), UINT(f.bands.size()), false), c.bandTree->GetGPUVirtualAddress());
    c.growTree(Card::copyTree(f.spots, f.spotCount), c.worldTree->GetGPUVirtualAddress());
    const UINT64 places[] = {c.worldTree->GetGPUVirtualAddress(), f.things, c.shapes->GetGPUVirtualAddress(),
                             c.corners->GetGPUVirtualAddress(),   f.moving, f.bandCorners};
    for (UINT i = 0; i < 6; i++) c.list->SetGraphicsRootShaderResourceView(6 + i, places[i]);
  }
  const D3D12_INDEX_BUFFER_VIEW cornerView = {c.corners ? c.corners->GetGPUVirtualAddress() : 0,
                                              UINT(c.allCorners.size() * sizeof(unsigned)), DXGI_FORMAT_R32_UINT};
  if (c.corners) c.list->IASetIndexBuffer(&cornerView);
}

// onlyDepth: not what it looks like, only what is in front.
void Graphics::drawLayer(const Frame& f, Layer layer, bool solid, bool onlyDepth) {
  Card& c = *card;
  const D3D12_VERTEX_BUFFER_VIEW fixed = {c.shapes ? c.shapes->GetGPUVirtualAddress() : 0,
                                          UINT(c.allPoints.size() * sizeof(Vertex)), sizeof(Vertex)};
  const D3D12_VERTEX_BUFFER_VIEW fresh = {f.moving, UINT(moving.size() * sizeof(Vertex)), sizeof(Vertex)};
  for (const Part& p : parts) {
    const Layer on = p.layer == Layer::Painted ? Layer::World : p.layer;
    if (on != layer || (p.blend == Blend::Solid) != solid) continue;
    if (onlyDepth && p.kind == 2) continue;
    c.list->SetPipelineState(onlyDepth                            ? c.deep
                             : p.kind == 2                        ? c.line[int(p.blend)]
                             : f.trace && p.blend != Blend::Added ? c.traced[int(p.blend)]
                                                                  : c.shape[int(p.blend)]);
    c.constants(p.kind ? f.still : p.first, unsigned(p.look));
    c.list->IASetVertexBuffers(0, 1, p.kind ? &fresh : &fixed);
    c.list->IASetPrimitiveTopology(p.kind == 0   ? D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST
                                   : p.kind == 1 ? D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP
                                                 : D3D_PRIMITIVE_TOPOLOGY_LINELIST);
    if (p.kind) {
      c.list->DrawInstanced(p.count, 1, p.first, 0);
      continue;
    }
    const auto& place = c.places[size_t(p.shape)];
    c.list->DrawIndexedInstanced(place.corners, p.count, place.firstCorner, place.firstPoint, 0);
  }
}

void Graphics::paintWorld(const Frame& f) {
  Card& c = *card;
  const auto depth = c.depthHeap->GetCPUDescriptorHandleForHeapStart();
  c.size(width, height);
  const auto target = c.target(WORLD_TARGET);
  const float black[] = {0, 0, 0, 1};
  c.list->OMSetRenderTargets(1, &target, FALSE, &depth);
  c.list->ClearRenderTargetView(target, black, 0, nullptr);
  c.list->ClearDepthStencilView(depth, D3D12_CLEAR_FLAG_DEPTH, 1, 0, 0, nullptr);
  // Rays cost a lot, so first find out what is in front, and then trace only for that.
  if (f.trace) {
    c.list->OMSetRenderTargets(0, nullptr, FALSE, &depth);
    drawLayer(f, Layer::World, true, true);
    c.list->OMSetRenderTargets(1, &target, FALSE, &depth);
  }
  drawLayer(f, Layer::World, true);
  c.constants(0, 0);
  c.cover(f.trace ? c.cloudy : c.sky);
  drawLayer(f, Layer::World, false);
  c.smooth(c.world, c.worldPicture);
}

// The world smeared by the speed, and the bike over it.
void Graphics::paintBike(const Frame& f) {
  Card& c = *card;
  const auto depth = c.depthHeap->GetCPUDescriptorHandleForHeapStart();
  c.change(c.depth, D3D12_RESOURCE_STATE_DEPTH_WRITE, READ);
  const auto target = c.target(BIKE_TARGET);
  c.list->OMSetRenderTargets(1, &target, FALSE, nullptr);
  c.constants(0, WORLD_PICTURE);
  c.cover(c.blur);
  c.change(c.depth, READ, D3D12_RESOURCE_STATE_DEPTH_WRITE);
  c.list->OMSetRenderTargets(1, &target, FALSE, &depth);
  c.list->ClearDepthStencilView(depth, D3D12_CLEAR_FLAG_DEPTH, 1, 0, 0, nullptr);
  if (f.trace) {
    c.list->OMSetRenderTargets(0, nullptr, FALSE, &depth);
    drawLayer(f, Layer::Bike, true, true);
    c.list->OMSetRenderTargets(1, &target, FALSE, &depth);
  }
  drawLayer(f, Layer::Bike, true);
  drawLayer(f, Layer::Bike, false);
  c.smooth(c.bike, c.full);
}

// Smaller and smaller, then added up again.
void Graphics::paintGlare() {
  Card& c = *card;
  const auto to = [&](int i) {
    const auto target = c.target(GLARE_TARGET + i);
    c.change(c.glare[i], READ, RENDER);
    c.list->OMSetRenderTargets(1, &target, FALSE, nullptr);
    c.size(std::max(1, width >> (i + 1)), std::max(1, height >> (i + 1)));
  };
  const auto pixel = [&](int i) {
    return std::pair{1 / float(std::max(1, width >> i)), 1 / float(std::max(1, height >> i))};
  };
  for (int i = 0; i < GLARE_SIZES; i++) {
    to(i);
    const auto [x, y] = pixel(i);
    c.constants(0, i ? unsigned(GLARE_PICTURE + i - 1) : unsigned(FULL_PICTURE), x, y, i ? 0 : 1);
    c.cover(c.shrink);
    c.change(c.glare[i], RENDER, READ);
  }
  for (int i = GLARE_SIZES - 1; i > 0; i--) {
    to(i - 1);
    const auto [x, y] = pixel(i + 1);
    c.constants(0, unsigned(GLARE_PICTURE + i), x, y);
    c.cover(c.grow);
    c.change(c.glare[i - 1], RENDER, READ);
  }
}

// The finished picture, and the dashboard or the menu over it.
void Graphics::paintScreen(const Frame& f, int screen) {
  Card& c = *card;
  c.change(c.back[screen], D3D12_RESOURCE_STATE_PRESENT, RENDER);
  c.change(c.depth, D3D12_RESOURCE_STATE_DEPTH_WRITE, READ);  // the lens wants to know how close the bike is
  const auto target = c.target(screen);
  c.list->OMSetRenderTargets(1, &target, FALSE, nullptr);
  c.size(width, height);
  c.constants(GLARE_PICTURE, FULL_PICTURE);
  c.change(c.depth, D3D12_RESOURCE_STATE_DEPTH_WRITE, READ);  // what is too close to the lens is not sharp
  c.cover(c.finish);
  c.change(c.depth, READ, D3D12_RESOURCE_STATE_DEPTH_WRITE);
  if (!flats.empty()) {
    const D3D12_VERTEX_BUFFER_VIEW view = {f.flats, UINT(flats.size() * sizeof(FlatPoint)), sizeof(FlatPoint)};
    c.constants(0, unsigned(letters));
    c.list->SetPipelineState(c.flat);
    c.list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c.list->IASetVertexBuffers(0, 1, &view);
    c.list->DrawInstanced(UINT(flats.size()), 1, 0, 0);
  }
}
