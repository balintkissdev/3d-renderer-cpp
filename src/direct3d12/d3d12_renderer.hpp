#ifndef D3D12_RENDERER_HPP_
#define D3D12_RENDERER_HPP_

#ifdef WINDOW_PLATFORM_WIN32

#include "d3d12_model.hpp"
#include "d3d12_skybox.hpp"
#include "renderer.hpp"
#include "utils.hpp"
#include "win32/win32_window.hpp"

#include <d3d12.h>
#include <d3dx12.h>
#include <dxgi1_6.h>
#include <winrt/base.h>

class Scene;

class D3D12Renderer : public Renderer
{
public:
    D3D12Renderer(Window& window,
                  const DrawProperties& drawProps,
                  const Camera& camera);
    ~D3D12Renderer() override;
    DISABLE_COPY_AND_MOVE(D3D12Renderer)

    bool init() final;
    void initImGuiBackend() final;
    void cleanup() final;
    void draw(const Scene& scene) final;
    void setVSyncEnabled(const bool vsyncEnabled) final
    {
        m_vsyncEnabled = vsyncEnabled;
    }

    bool createVertexBuffer(void* initData,
                            const UINT size,
                            const UINT stride,
                            winrt::com_ptr<ID3D12Resource>& vertexBufferOut,
                            D3D12_VERTEX_BUFFER_VIEW& vertexBufferViewOut);
    bool createIndexBuffer(void* initData,
                           const UINT size,
                           winrt::com_ptr<ID3D12Resource>& indexBufferOut,
                           D3D12_INDEX_BUFFER_VIEW& indexBufferViewOut);

    [[nodiscard]] ID3D12Device* device() const { return m_device.get(); }
    [[nodiscard]] ID3D12GraphicsCommandList* commandList() const
    {
        return m_commandList.get();
    }

private:
    // See this link for HLSL Constant Buffer layout rules:
    // https://maraneshi.github.io/HLSL-ConstantBufferLayoutVisualizer/
    static constexpr size_t CONSTANT_BUFFER_ALIGNMENT = 256;
#define CB_ALIGNMENT_ASSERT(cb, name)                            \
    static_assert((sizeof(cb) % CONSTANT_BUFFER_ALIGNMENT) == 0, \
                  name " size must be 256-byte aligned")
    struct alignas(CONSTANT_BUFFER_ALIGNMENT) MVPConstantBuffer
    {
        DirectX::XMFLOAT4X4 model;
        DirectX::XMFLOAT4X4 view;
        DirectX::XMFLOAT4X4 projection;
        DirectX::XMFLOAT4X4 normalMatrix;
    };
    CB_ALIGNMENT_ASSERT(MVPConstantBuffer, "MVP Constant Buffer");

    struct alignas(CONSTANT_BUFFER_ALIGNMENT) MaterialConstantBuffer
    {
        DirectX::XMFLOAT3 color;
        float specularReflectivity;
        DirectX::XMFLOAT3 viewPos;
        float shininess;
        DirectX::XMFLOAT3 lightDirection;
        uint8_t padding[212];
    };
    CB_ALIGNMENT_ASSERT(MaterialConstantBuffer, "Material Constant Buffer");

    static constexpr auto MAX_FRAME_COUNT = 2;

    static constexpr DXGI_FORMAT DEPTH_STENCIL_FORMAT
        = DXGI_FORMAT_D24_UNORM_S8_UINT;
    static constexpr auto MAX_MODEL_SCENE_NODE_COUNT = 256;

    CD3DX12_VIEWPORT m_viewport;
    CD3DX12_RECT m_scissorRect;

    winrt::com_ptr<ID3D12Device> m_device;
    winrt::com_ptr<IDXGISwapChain3> m_swapChain;
    winrt::com_ptr<ID3D12CommandQueue> m_commandQueue;
    std::array<winrt::com_ptr<ID3D12CommandAllocator>, MAX_FRAME_COUNT>
        m_commandAllocators;
    winrt::com_ptr<ID3D12GraphicsCommandList> m_commandList;
    winrt::com_ptr<ID3D12DescriptorHeap> m_rtvDescriptorHeap;
    UINT m_rtvDescriptorHeapSize;
    winrt::com_ptr<ID3D12DescriptorHeap> m_dsvDescriptorHeap;

    static constexpr auto NULL_CBV_COUNT = 1;
    static constexpr auto CB_PER_MODEL_COUNT = 2;
    static constexpr auto SKYBOX_TEXTURE_SRV_COUNT = 1;
    static constexpr auto IMGUI_FONT_TEXTURE_SRV_COUNT = 1;
    static constexpr auto MAX_CBV_SRV_UAV_DESCRIPTOR_COUNT
        = NULL_CBV_COUNT + (MAX_MODEL_SCENE_NODE_COUNT * CB_PER_MODEL_COUNT)
        + SKYBOX_TEXTURE_SRV_COUNT + IMGUI_FONT_TEXTURE_SRV_COUNT;
    winrt::com_ptr<ID3D12DescriptorHeap> m_cbvSrvUavDescriptorHeap;
    UINT m_cbvSrvUavDescriptorHeapSize;

    std::vector<winrt::com_ptr<ID3D12Resource>> m_uploadBuffers;

    std::array<winrt::com_ptr<ID3D12Resource>, MAX_FRAME_COUNT> m_renderTargets;
    winrt::com_ptr<ID3D12Resource> m_depthStencil;
    // TODO: Move model PSO out of D3D12Renderer
    winrt::com_ptr<ID3D12RootSignature> m_modelRootSignature;

    enum class ModelPSOInstance : uint8_t
    {
        Gouraud,
        Phong,
        BlinnPhong,

        Count,
    };
    std::array<winrt::com_ptr<ID3D12PipelineState>,
               static_cast<size_t>(ModelPSOInstance::Count)>
        m_modelPsos;

    std::vector<winrt::com_ptr<ID3D12Resource>> m_mvpConstantBuffers;
    std::vector<winrt::com_ptr<ID3D12Resource>> m_materialConstantBuffers;
    std::vector<uint8_t*> m_mvpCbvDataBegin;
    std::vector<uint8_t*> m_materialCbvDataBegin;

    winrt::com_ptr<ID3D12Fence> m_fence;
    UINT m_currentFrameIndex;
    UINT64 m_fenceValues[MAX_FRAME_COUNT];
    HANDLE m_fenceEvent;

    std::vector<D3D12Model> m_models;
    D3D12Skybox m_skybox;

    bool m_tearingEnabled;
    bool m_vsyncEnabled;

    bool createDevice();
    bool createDescriptorHeaps();
    bool createFrameResources();
    bool createDSV();
    bool createCBVs();
    template <typename ConstantBufferType>
    bool createConstantBufferAndView(
        const CD3DX12_HEAP_PROPERTIES& heapProperties,
        winrt::com_ptr<ID3D12Resource>& constantBuffer,
        INT cbvDescriptorHeapIndex,
        uint8_t*& cbvDataBegin);
    bool createModelRootSignature();
    bool createModelPSO();
    bool createSyncObjects();
    bool loadAssets();

    bool createBuffer(void* initData,
                      const UINT size,
                      winrt::com_ptr<ID3D12Resource>& defaultBufferOut);

    void drawModels(const Scene& scene,
                    MVPConstantBuffer& mvpConstantBufferData,
                    MaterialConstantBuffer& materialConstantBufferData);
    void drawGui();
    void screenshot();

    // Acts as GPU-to-CPU synchronization point, puts CPU to sleep until GPU
    // signals back work done. Assumes a complete pipeline flush, as GPU
    // commands are guaranteed to be consumed until the sync command is reached
    // and GPU is guaranteed to be idle. Independent from frame and sync point
    // is set up within current frame.
    void waitForGPU();
    void waitForPreviousFrame();

    void flushGPUUploads();
};

#endif  // WINDOW_PLATFORM_WIN32
#endif  // D3D12_RENDERER_HPP_
