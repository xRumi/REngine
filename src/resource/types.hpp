#include "glm/glm.hpp"

struct Vertex {
    glm::vec3 position;
    glm::vec4 color;
    glm::vec2 texCoord;
    glm::vec3 normal;
    glm::vec4 tangent;
    glm::vec4 weights;
    glm::vec4 joints;
};