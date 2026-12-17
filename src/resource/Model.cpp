#include "Model.hpp"
#include "glm/gtc/quaternion.hpp"
#include "resource/types.hpp"
#include "fastgltf/tools.hpp"
#include <fastgltf/glm_element_traits.hpp>

void Model::loadFromGLTF(fastgltf::Parser& parser, const std::filesystem::path& path) {
    auto data = fastgltf::GltfDataBuffer::FromPath(path);

    if (data.has_error()) {
        logger.error("Error reading '%s'", path.c_str());
    }

    auto asset = parser.loadGltf(data.get(), path.parent_path(), fastgltf::Options::LoadExternalBuffers | fastgltf::Options::LoadExternalImages | fastgltf::Options::DecomposeNodeMatrices);
    if (asset.has_error()) {
        logger.error("Error parsing '%s", path.c_str());
    }

    if (asset->scenes.size() != 1) {
        logger.error("Expected one scene, got %d", asset->scenes.size());
    }

    loadMeshes(asset.get());

    for (auto& gltfNode : asset->nodes) {
        auto node = std::make_unique<Node>();
        node->name = gltfNode.name;
        node->visible = gltfNode.visible;

        auto trs = std::get<fastgltf::TRS>(gltfNode.transform);
        node->translation = glm::vec3(trs.translation[0], trs.translation[1], trs.translation[2]);
        node->rotation = glm::quat(trs.rotation[3], trs.rotation[0], trs.rotation[1], trs.rotation[2]);
        node->scale = glm::vec3(trs.scale[0], trs.scale[1], trs.scale[2]);
        node->updateLocalTransform();

        if (gltfNode.meshIndex.has_value()) {
            node->mesh = meshes.at(gltfNode.meshIndex.value()).get();
        }

        nodes.emplace_back(std::move(node));
    }

    auto scene = asset->scenes[0];
    for (int i = 0; i < scene.nodeIndices.size(); i++) {
        rootNodes_.push_back(nodes[scene.nodeIndices[i]].get());
    }

    for (int i = 0; i < asset->nodes.size(); i++) {
        auto gltfNode = asset->nodes[i];
        Node* node = nodes[i].get();

        for (int j = 0; j < gltfNode.children.size(); j++) {
            node->children.push_back(nodes[gltfNode.children[j]].get());
        }
    }

    logger.info("'%s' loaded", path.c_str());
}

std::string listAttributes(std::vector<fastgltf::Attribute> attributes) {
    std::string str;
    for (const auto& a : attributes) {
        str.append(a.name + ", ");
    }
    return str;
}

MeshId getNextMeshId() {
    static MeshId id{1};
    return id++;
}

void Model::loadMeshes(fastgltf::Asset& asset) {
    for (auto gltfMesh : asset.meshes) {
        Mesh mesh{};
        mesh.id = getNextMeshId();
        mesh.name = gltfMesh.name;

        std::vector<uint32_t> indices;
        std::vector<Vertex> vertices;

        for (const auto& p : gltfMesh.primitives) {
            logger.debug("Found %d attributes: %s", p.attributes.size(), listAttributes(p.attributes).c_str());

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
                logger.warn("Does not have indices, generating..");
                mp.indexCount = posAccessor.count;
                indices.reserve(indices.size() + mp.indexCount);

                for (uint32_t idx = 0; idx < mp.indexCount; idx++) {
                    indices.push_back(initialVertexOffset + idx);
                }
            }
            mesh.primitives.push_back(mp);

            // Position
            vertices.resize(initialVertexOffset + posAccessor.count);
            fastgltf::iterateAccessorWithIndex<glm::vec3>(asset, posAccessor, [&](glm::vec3 pos, std::size_t index) {
                vertices[initialVertexOffset + index].position = pos;
            });

            // Color; can be vec4 or vec3
            if (auto colorIt = p.findAttribute("COLOR_0"); colorIt != p.attributes.end()) {
                auto& accessor = asset.accessors[colorIt->accessorIndex];
                if (accessor.type == fastgltf::AccessorType::Vec4) {
                    fastgltf::iterateAccessorWithIndex<glm::vec4>(asset, accessor, [&](glm::vec4 color, std::size_t index) {
                        vertices[initialVertexOffset + index].color = color;
                    });
                } else if (accessor.type == fastgltf::AccessorType::Vec3) {
                    fastgltf::iterateAccessorWithIndex<glm::vec3>(asset, accessor, [&](glm::vec3 color, std::size_t index) {
                        vertices[initialVertexOffset + index].color = glm::vec4(color, 1.0f);
                    });
                } else {
                    logger.error("Unknown accessor type");
                }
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

            // TODO: Joints & Weights
        }

        mesh.indices = std::move(indices);
        mesh.vertices = std::move(vertices);

        meshes.push_back(std::make_unique<Mesh>(std::move(mesh)));
    }
}

void Node::updateLocalTransform() {
    glm::mat4 T = glm::translate(glm::mat4(1.0f), translation);
    glm::mat4 R = glm::mat4_cast(rotation);
    glm::mat4 S = glm::scale(glm::mat4(1.0f), scale);

    localTransform = T * R * S;
}

void Node::updateTransform(const glm::mat4& parentTransform) {
    worldTransform = parentTransform * localTransform;

    transform_.write(worldTransform);

    for (Node* child : children) {
        child->updateTransform(worldTransform);
    }
}