#include "d3d12_model.hpp"

#include "d3d12_renderer.hpp"
#include "logger.hpp"
#include "meshimporter.hpp"

namespace fs = std::filesystem;

std::optional<D3D12Model> D3D12Model::create(D3D12Renderer& renderer,
                                             const fs::path& filePath)
{
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    const std::string filePathStr = filePath.string();
    if (!MeshImporter::loadFromFile(filePath,
                                    vertices,
                                    indices,
                                    MeshImporter::Winding::Clockwise))
    {
        logger::trace("ERROR: unable to load mesh at '{}'", filePathStr);
        return std::nullopt;
    }

    D3D12Model model;

    const UINT vertexBufferSize
        = static_cast<UINT>(sizeof(vertices[0]) * vertices.size());
    if (!renderer.createVertexBuffer(vertices.data(),
                                     vertexBufferSize,
                                     sizeof(Vertex),
                                     model.m_vertexBuffer,
                                     model.m_vertexBufferView))
    {
        logger::trace("ERROR: unable to create vertex buffer for mesh at '{}'",
                      filePathStr);
        return std::nullopt;
    }

    const UINT indexBufferSize
        = static_cast<UINT>(sizeof(indices[0]) * indices.size());
    if (!renderer.createIndexBuffer(indices.data(),
                                    indexBufferSize,
                                    model.m_indexBuffer,
                                    model.m_indexBufferView))
    {
        logger::trace("ERROR: unable to create index buffer for mesh at '{}'",
                      filePathStr);
        return std::nullopt;
    }
    model.m_indexCount = static_cast<UINT>(indices.size());

    return model;
}

D3D12Model::D3D12Model()
    : m_indexCount{0}
{
}

D3D12Model::D3D12Model(D3D12Model&& other) noexcept = default;
D3D12Model& D3D12Model::operator=(D3D12Model&& other) noexcept = default;

