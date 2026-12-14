#include "Model.hpp"
#include "core/logger.hpp"
#include "glm/gtc/quaternion.hpp"
#include "resource/types.hpp"
#include "fastgltf/tools.hpp"
#include <fastgltf/glm_element_traits.hpp>

void Model::loadFromGLTF(fastgltf::Parser& parser, const std::filesystem::path path) {
    logger.info("Load from '%s'", path.c_str());

    auto data = fastgltf::GltfDataBuffer::FromPath(path);
    if (data.has_error()) {
        logger.error("Error reading");
    }

    auto asset = parser.loadGltf(data.get(), path.parent_path(), fastgltf::Options::LoadExternalBuffers | fastgltf::Options::LoadExternalImages | fastgltf::Options::DecomposeNodeMatrices);
    if (asset.has_error()) {
        logger.error("Error parsing");
    }

    if (asset->scenes.size() != 1) {
        logger.error("Expected one scene, got %d", asset->scenes.size());
    }

    loadMeshes(asset.get());

    for (auto& gltfNode : asset->nodes) {
        auto node = std::make_unique<Node>();
        node->name = gltfNode.name;

        auto trs = std::get<fastgltf::TRS>(gltfNode.transform);
        node->translation = glm::vec3(trs.translation[0], trs.translation[1], trs.translation[2]);
        node->rotation = glm::quat(trs.rotation[3], trs.rotation[0], trs.rotation[1], trs.rotation[2]);
        node->scale = glm::vec3(trs.scale[0], trs.scale[1], trs.scale[2]);
        node->updateLocalTransform();

        if (gltfNode.meshIndex.has_value()) {
            node->mesh = &meshes.at(gltfNode.meshIndex.value());
        }

        nodes.emplace_back(std::move(node));
    }

    auto scene = asset->scenes[0];
    for (int i = 0; i < scene.nodeIndices.size(); i++) {
        rootNodes.push_back(nodes[scene.nodeIndices[i]].get());
    }

    for (int i = 0; i < asset->nodes.size(); i++) {
        auto gltfNode = asset->nodes[i];
        Node* node = nodes[i].get();

        for (int j = 0; j < gltfNode.children.size(); j++) {
            node->children.push_back(nodes[gltfNode.children[j]].get());
        }
    }
}

std::string listAttributes(std::vector<fastgltf::Attribute> attributes) {
    std::string str;
    for (const auto& a : attributes) {
        str.append(a.name + ", ");
    }
    return str;
}

void Model::loadMeshes(fastgltf::Asset& asset) {
    for (auto gltfMesh : asset.meshes) {
        Mesh mesh{};
        mesh.name = gltfMesh.name;

        std::vector<uint32_t> indices;
        std::vector<Vertex> vertices;

        for (const auto& p : gltfMesh.primitives) {
            logger.info("Found %d attributes: %s", p.attributes.size(), listAttributes(p.attributes).c_str());

            auto posIt = p.findAttribute("POSITION");
            if (posIt == p.attributes.end()) continue;
            auto& posAccessor = asset.accessors[posIt->accessorIndex];

            // Indices
            uint32_t initialVertexOffset = vertices.size();
            MeshPrimitive mp{};
            mp.startIndex = indices.size();
            if (p.indicesAccessor.has_value()) {
                auto& indexAccessor = asset.accessors[p.indicesAccessor.value()];
                mp.indexCount = indexAccessor.count;
                indices.reserve(indices.size() + mp.indexCount);

                fastgltf::iterateAccessor<uint32_t>(asset, indexAccessor, [&](uint32_t idx) {
                    indices.push_back(initialVertexOffset + idx);
                });
            } else {
                logger.info("Does not have indices, generating..");
                mp.indexCount = posAccessor.count;
                indices.reserve(indices.size() + mp.indexCount);

                for (uint32_t idx = 0; idx < mp.indexCount; idx++) {
                    indices.push_back(initialVertexOffset + idx);
                }
            }
            mesh.primitives.push_back(mp);

            // Position
            vertices.resize(initialVertexOffset + posAccessor.count);
            fastgltf::iterateAccessor<glm::vec3>(asset, posAccessor, [&](glm::vec3 pos) {
                Vertex vertex{};
                vertex.position = pos;
                vertices.push_back(vertex);
            });

            // Color
            if (auto colorIt = p.findAttribute("COLOR_0"); colorIt != p.attributes.end()) {
                fastgltf::iterateAccessorWithIndex<glm::vec4>(asset, asset.accessors[colorIt->accessorIndex], [&](glm::vec4 color, std::size_t index) {
                    vertices[initialVertexOffset + index].color = color;
                });
            }

            // Normal
            if (auto normIt = p.findAttribute("NORMAL"); normIt != p.attributes.end()) {
                fastgltf::iterateAccessorWithIndex<glm::vec3>(asset, asset.accessors[normIt->accessorIndex], [&](glm::vec3 normal, std::size_t index) {
                    vertices[initialVertexOffset + index].normal = normal;
                });
            }

            // TexCoord
            if (auto texIt = p.findAttribute("TEXCOORD_0"); texIt != p.attributes.end()) {
                fastgltf::iterateAccessorWithIndex<glm::vec2>(asset, asset.accessors[texIt->accessorIndex], [&](glm::vec2 texCoord, std::size_t index) {
                    vertices[initialVertexOffset + index].texCoord = texCoord;
                });
            }

            // Tangent
            if (auto tanIt = p.findAttribute("TANGENT"); tanIt != p.attributes.end()) {
                fastgltf::iterateAccessorWithIndex<glm::vec4>(asset, asset.accessors[tanIt->accessorIndex], [&](glm::vec4 tangent, std::size_t index) {
                    vertices[initialVertexOffset + index].tangent = tangent;
                });
            }
        }

        mesh.indices = std::move(indices);
        mesh.vertices = std::move(vertices);

        meshes.push_back(std::move(mesh));
    }
}

void Node::updateLocalTransform() {
    glm::mat4 T = glm::translate(glm::mat4(1.0f), translation);
    glm::mat4 R = glm::mat4_cast(rotation);
    glm::mat4 S = glm::scale(glm::mat4(1.0f), scale);

    localTransform = T * R * S;
}

void Node::refreshTransform(const glm::mat4& parentTransform) {
    worldTransform = parentTransform * localTransform;

    for (Node* child : children) {
        child->refreshTransform(worldTransform);
    }
}