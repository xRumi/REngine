#include "Model.hpp"
#include "glm/gtc/quaternion.hpp"
#include "resource/types.hpp"
#include "fastgltf/tools.hpp"
#include <fastgltf/glm_element_traits.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

void Model::loadFromGLTF(fastgltf::Parser &parser, const std::filesystem::path &path) {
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

    loadDefaults();
    loadMeshes(asset.get());
    loadNodes(asset.get());

    for (int i = 0; i < asset->nodes.size(); i++) {
        auto gltfNode = asset->nodes[i];
        Node* node = nodes[i].get();

        for (int j = 0; j < gltfNode.children.size(); j++) {
            Node* children = nodes[gltfNode.children[j]].get();
            children->parent = node;
            node->children.push_back(children);
        }
    }

    for (const auto& node : nodes) {
        if (!node->parent) {
            rootNodes_.push_back(node.get());
            node->updateTransform(glm::mat4{1.0f});
        }
    }

    logger.info("'%s' loaded", path.string().c_str());
}

std::string listAttributes(std::vector<fastgltf::Attribute> attributes) {
    std::string str;
    for (const auto& a : attributes) {
        str.append(a.name + ", ");
    }
    return str;
}

void Model::loadMeshes(fastgltf::Asset& asset) {
    int materialOffset = materials.size();

    for (auto gltfMesh : asset.meshes) {
        auto mesh = std::make_unique<Mesh>();
        mesh->name = gltfMesh.name;

        std::vector<uint32_t> indices;
        std::vector<Vertex> vertices;

        for (const auto& p : gltfMesh.primitives) {
            MeshPrimitive mp{};
            if (p.materialIndex.has_value()) {
                mp.material = loadMaterial(asset, p.materialIndex.value());
            } else mp.material = materials[0].get();

            logger.debug("Found %d attributes: %s", p.attributes.size(), listAttributes(p.attributes).c_str());

            auto posIt = p.findAttribute("POSITION");
            if (posIt == p.attributes.end()) continue;
            auto& posAccessor = asset.accessors[posIt->accessorIndex];

            // Indices
            uint32_t initialVertexOffset = vertices.size();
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
            mesh->primitives.push_back(mp);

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

        mesh->indices = std::move(indices);
        mesh->vertices = std::move(vertices);

        meshes.push_back(std::move(mesh));
    }
}

void Model::loadNodes(fastgltf::Asset &asset) {
    for (auto& gltfNode : asset.nodes) {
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
}

void loadTextureFromMemory(Texture& texture, const fastgltf::sources::Array& array) {
    (void)stbi__mul2shorts_valid;
    (void)stbi__addints_valid;
    int width = 0, height = 0, channel = 0;
    stbi_uc* pixels = stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(array.bytes.data()), array.bytes.size(), &width, &height, &channel, STBI_rgb_alpha);
    if (!pixels) {
        logger.warn("Failed to load image, skipping");
        return;
    }
    texture.height = height;
    texture.width = width;
    texture.data = pixels;
}

Texture* Model::loadTexture(const fastgltf::Asset& asset, int textureIndex) {
    const auto& gTex = asset.textures.at(textureIndex);
    if (!gTex.imageIndex.has_value()) {
        logger.error("Texture without image");
    }

    Texture* ret{};

    std::visit(fastgltf::visitor{
        [](const auto&) {},
        [&](const fastgltf::sources::Array& array) {
            std::unique_ptr<Texture> texture = std::make_unique<Texture>();
            ret = texture.get();
            loadTextureFromMemory(*texture, array);
            textures.push_back(std::move(texture));
        },
    }, asset.images[gTex.imageIndex.value()].data);

    return ret;
}

Material* Model::loadMaterial(const fastgltf::Asset& asset, int materialIndex) {
    const auto& gMat = asset.materials.at(materialIndex);
    std::unique_ptr<Material> material = std::make_unique<Material>();

    Material* ret = material.get();

    if (gMat.pbrData.baseColorTexture.has_value()) {
        material->baseColor = loadTexture(asset, gMat.pbrData.baseColorTexture.value().textureIndex);
    } else material->baseColor = textures[1].get();

    materials.push_back(std::move(material));
    return ret;
}

Model::~Model() {
    if (textures.size() > 1) {
        std::free(textures[0]->data);
        std::free(textures[1]->data);
    }
}

void Model::loadDefaults() {
    // Make default texture.
    std::unique_ptr<Texture> texture_0 = std::make_unique<Texture>();
    std::unique_ptr<Texture> texture_255 = std::make_unique<Texture>();

    texture_0->data = std::malloc(sizeof(uint32_t));
    texture_255->data = std::malloc(sizeof(uint32_t));
    std::memset(texture_0->data, 0, sizeof(uint32_t));
    std::memset(texture_255->data, 255, sizeof(uint32_t));

    textures.push_back(std::move(texture_0));
    textures.push_back(std::move(texture_255));

    // Make default material.
    std::unique_ptr<Material> material = std::make_unique<Material>();

    material->baseColor = textures[1].get();

    materials.push_back(std::move(material));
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