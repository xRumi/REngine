#include "Model.hpp"
#include "glm/gtc/quaternion.hpp"
#include "resource/types.hpp"
#include "fastgltf/tools.hpp"
#include <fastgltf/glm_element_traits.hpp>
#include <algorithm>
#include "glm/ext/quaternion_common.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

void markNodeAndChildrenAnimated(Node* node) {
    if (!node) return;
    node->animated = true;
    for (auto& child : node->children) {
        markNodeAndChildrenAnimated(child);
    }
}

void Model::loadFromGLTF(fastgltf::Parser &parser, const std::filesystem::path &path) {
    auto data = fastgltf::GltfDataBuffer::FromPath(path);

    if (data.has_error()) {
        logger.error("Error reading '%s'", path.c_str());
    }

    auto asset = parser.loadGltf(data.get(), path.parent_path(), fastgltf::Options::LoadExternalBuffers | fastgltf::Options::LoadExternalImages | fastgltf::Options::DecomposeNodeMatrices);
    if (asset.has_error()) {
        logger.error("Error parsing '%s", path.c_str());
    }

    loadDefaults();
    loadMeshes(asset.get());
    loadNodes(asset.get());
    loadAnimations(asset.get());

    // Construct Node hierarchy.
    for (int i = 0; i < asset->nodes.size(); i++) {
        auto gltfNode = asset->nodes[i];
        Node* node = nodes[i].get();

        for (int j = 0; j < gltfNode.children.size(); j++) {
            Node* children = nodes[gltfNode.children[j]].get();
            children->parent = node;
            node->children.push_back(children);
        }
    }

    // Mark Nodes and their children animated.
    for (auto& animation : animations) {
        for (auto& channel : animation->channels) {
            markNodeAndChildrenAnimated(channel.targetNode);
        }
    }

    // Update node transform.
    for (const auto& node : nodes) {
        if (!node->parent) {
            rootNodes.push_back(node.get());
            node->updateWorldTransform(glm::mat4{1.0f});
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

void Model::loadAnimations(fastgltf::Asset &asset) {
    for (auto& gAni : asset.animations) {
        std::unique_ptr<AnimationClip> animation = std::make_unique<AnimationClip>();
        animation->name = gAni.name;

        float maxDuration{};
        for (int i = 0; i < gAni.channels.size(); i++) {
            AnimationChannel channel;

            auto& gChan = gAni.channels.at(i);
            auto& gSamp = gAni.samplers.at(i);

            if (gChan.nodeIndex.has_value()) {
                channel.targetNode = nodes[gChan.nodeIndex.value()].get();
            }
            switch (gChan.path) {
                case fastgltf::AnimationPath::Translation: channel.path = AnimationChannel::Path::Translation; break;
                case fastgltf::AnimationPath::Rotation: channel.path = AnimationChannel::Path::Rotation; break;
                case fastgltf::AnimationPath::Scale: channel.path = AnimationChannel::Path::Scale; break;
                case fastgltf::AnimationPath::Weights:
                default: logger.error("Unknown animaiton channel path");
            }
            switch (gSamp.interpolation) {
                case fastgltf::AnimationInterpolation::Linear: channel.interpolation = AnimationChannel::Interpolation::Linear; break;
                case fastgltf::AnimationInterpolation::Step: channel.interpolation = AnimationChannel::Interpolation::Step; break;
                case fastgltf::AnimationInterpolation::CubicSpline: channel.interpolation = AnimationChannel::Interpolation::CubicSpline; break;
                default: logger.error("Unknown animation interpolation");
            }

            const auto& inputs = asset.accessors.at(gSamp.inputAccessor);
            if (inputs.type == fastgltf::AccessorType::Scalar && inputs.componentType == fastgltf::ComponentType::Float) {
                fastgltf::iterateAccessor<float>(asset, inputs, [&](const float v) {
                    channel.timestamps.push_back(v);
                });
            } else logger.error("Unknown input accessor type or component type");

            const auto& outputs = asset.accessors.at(gSamp.outputAccessor);
            if (outputs.type == fastgltf::AccessorType::Vec4) {
                fastgltf::iterateAccessor<glm::vec4>(asset, outputs, [&](const glm::vec4& v) {
                    channel.values.push_back(v);
                });
            } else if (outputs.type == fastgltf::AccessorType::Vec3) {
                fastgltf::iterateAccessor<glm::vec3>(asset, asset.accessors.at(gSamp.outputAccessor), [&](const glm::vec3& v) {
                    channel.values.push_back(glm::vec4(v, 0));
                });
            } else logger.error("Unknown output accessor type");

            maxDuration = std::max(maxDuration, *std::max_element(channel.timestamps.begin(), channel.timestamps.end()));
            animation->channels.push_back(std::move(channel));
        }
        animation->duration = maxDuration;

        animations.push_back(std::move(animation));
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
void Node::updateWorldTransform(const glm::mat4& parentTransform) {
    worldTransform = parentTransform * localTransform;

    for (auto child : children) {
        child->updateWorldTransform(worldTransform);
    }
}

void AnimatedNode::updateLocalTransform() {
    glm::mat4 T = glm::translate(glm::mat4(1.0f), translation);
    glm::mat4 R = glm::mat4_cast(rotation);
    glm::mat4 S = glm::scale(glm::mat4(1.0f), scale);

    localTransform = T * R * S;
}

void AnimatedNode::updateWorldTransform(const glm::mat4 &parentTransform) {
    worldTransform = parentTransform * localTransform;

    transform_.write(worldTransform);

    for (auto child : children) {
        child->updateWorldTransform(worldTransform);
    }
}
AnimationPlayer::AnimationPlayer(Model &model) : model(model) {
    model.forEachNode([this](const Node& node) {
        if (!node.animated) return;

        std::unique_ptr<AnimatedNode> animatedNode = std::make_unique<AnimatedNode>();

        animatedNode->nodePtr = &node;
        animatedNode->translation = node.translation;
        animatedNode->rotation = node.rotation;
        animatedNode->scale = node.scale;
        animatedNode->updateLocalTransform();

        if (!node.parent || !node.parent->animated) {
            rootNodes.push_back(animatedNode.get());
        }

        nodeMap[node.id] = std::move(animatedNode);
    });

    // Construct AnimatedNode hierarchy.
    model.forEachNode([this](const Node& node) {
        if (!node.animated) return;

        AnimatedNode* animatedNode = nodeMap.at(node.id).get();

        for (const auto& child : node.children) {
            if (!child->animated) continue;
            animatedNode->children.push_back(nodeMap.at(child->id).get());
        }
    });

    model.forEachAnimation([this](const AnimationClip& animation) {
        duration = std::max(duration, animation.duration);
    });

    // Kickstart everything.
    update(0);
}

void AnimationPlayer::update(float dt) {
    playTime += dt;

    applyAnimations();

    if (playTime > duration) playTime = 0.0f;

    for (auto& node : rootNodes) {
        glm::mat4 parentTransform{1.0f};
        if (node->nodePtr->parent) {
            parentTransform = node->nodePtr->parent->transform();
        }
        node->updateWorldTransform(parentTransform);
    }
}

void AnimationPlayer::applyAnimations() {
    model.forEachAnimation([this](const AnimationClip& animation) {
        for (const auto& channel : animation.channels) {
            if (!channel.targetNode) continue;
            applyAnimation(channel);
        }
    });
    for (auto& [id, node] : nodeMap) {
        node->updateLocalTransform();
    }
}

void applyAnimationToNode(AnimatedNode* node, std::variant<glm::vec4, glm::quat> result, AnimationChannel::Path path) {
    switch (path) {
        case AnimationChannel::Path::Translation: node->translation = std::get<glm::vec4>(result); break;
        case AnimationChannel::Path::Rotation: node->rotation = std::get<glm::quat>(result); break;
        case AnimationChannel::Path::Scale: node->scale = std::get<glm::vec4>(result); break;
        default: logger.error("Animation path type unknown");
    }
}

glm::quat toQuatFromVec4(const glm::vec4& v) {
    return glm::quat(v[3], v[0], v[1], v[2]);
}

void AnimationPlayer::applyAnimation(const AnimationChannel& channel) {
    if (channel.timestamps.size() < 2) return;

    float _time = std::clamp(playTime, channel.timestamps.front(), channel.timestamps.back());

    int i = 1;
    for (; i < channel.timestamps.size() && channel.timestamps[i] <= _time; i++);
    i = std::clamp(i, 0, static_cast<int>(channel.timestamps.size()) - 1);

    const auto& a = channel.values[i - 1];
    const auto& b = channel.values[i];

    float t = (_time - channel.timestamps[i - 1]) / (channel.timestamps[i] - channel.timestamps[i - 1]);

    AnimatedNode* node = nodeMap[channel.targetNode->id].get();

    // if (channel.path == AnimationChannel::Path::Translation) {
    //     logger.debug("%.2f", t);
    //     logger.debugVec3(node->translation);
    // }

    switch (channel.interpolation) {
        case AnimationChannel::Interpolation::Linear: {
            if (channel.path == AnimationChannel::Path::Rotation) {
                applyAnimationToNode(node, glm::slerp(toQuatFromVec4(a), toQuatFromVec4(b), t), channel.path);
                break;
            }
            applyAnimationToNode(node, glm::mix(a, b, t), channel.path);
            break;
        }
        case AnimationChannel::Interpolation::Step:
        case AnimationChannel::Interpolation::CubicSpline:
        default: logger.error("Animation interpolation type unknown");
    }
}