#include "Renderers/BaseRenderer.hpp"
#include <directx/d3d12.h>

class RTRenderer final : public BaseRenderer
{
    // Color m_triangleColor{1.F, 0.F, 0.F, 1.F};
    // Vertex *m_vertices = nullptr;
    // UINT m_verticesCount = 0;
    // ComPtr<ID3D12Resource> m_vertexBuffer;
    // D3D12_VERTEX_BUFFER_VIEW m_vertexBufferView;
    ComPtr<ID3D12RootSignature> m_rootSignature;
    // bool m_triangleTranslation = false;
    // bool m_triangleRotation = false;
    // bool m_triangleCheckeredPattern = false;
    ComPtr<ID3D12GraphicsCommandList4> m_RTGraphicsCommandList;

    void setupCommands(const FrameData &frameData) override;
    ComPtr<ID3D12PipelineState> setupPipelineState();
    void init();
    // void resetVertexBuffer() noexcept;
    // void createVertexBufferNonCheckered();
    // void createVertexBufferCheckered();

  public:
    RTRenderer(HWND handle);
    RTRenderer(HWND handle, const Color &triangleColor);
};