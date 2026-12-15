#include <cstdlib>
#include <algorithm>
#include <png++/png.hpp>
#include <glm/gtc/constants.hpp>
#include <iostream>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <cmath>
#include <nlohmann/json.hpp>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "GLSL.h"
#include "OpenGLCamera.h"
#include "SceneLoader.h"
#include "SceneParser_JSON.h"
#include <memory>
#include "OpenGLTriangle.h"

const int MAX_LIGHTS = 16;

std::vector<float> createSphere(int depth, float radius)
{
    const glm::vec3 top(0.0f, 1.0f, 0.0f);
    const glm::vec3 bottom(0.0f, -1.0f, 0.0f);
    const glm::vec3 left(-1.0f, 0.0f, 0.0f);
    const glm::vec3 right(1.0f, 0.0f, 0.0f);
    const glm::vec3 front(0.0f, 0.0f, 1.0f);
    const glm::vec3 back(0.0f, 0.0f, -1.0f);

    const OpenGLTriangle faces[] = {
        OpenGLTriangle(top, front, right),
        OpenGLTriangle(top, right, back),
        OpenGLTriangle(top, back, left),
        OpenGLTriangle(top, left, front),

        OpenGLTriangle(bottom, right, front),
        OpenGLTriangle(bottom, back, right),
        OpenGLTriangle(bottom, left, back),
        OpenGLTriangle(bottom, front, left)
    };

    std::vector<float> vertices;

    for (const OpenGLTriangle& face : faces) {
        face.subdivide(depth, radius, vertices);
    }

    std::vector<float> texturedVertices;
    texturedVertices.reserve(vertices.size() / 6 * 8);

    const float pi = glm::pi<float>();

    // Process one triangle at a time
    for (size_t i = 0; i < vertices.size(); i += 18) {

        glm::vec2 uv[3];
        bool pole[3];

        // Calculate texture coordinates for each vertex
        for (int j = 0; j < 3; j++) {

            size_t index = i + j * 6;

            glm::vec3 pos(
                vertices[index],
                vertices[index + 1],
                vertices[index + 2]
            );

            pos = glm::normalize(pos);

            float u = 0.5f - atan2(pos.z, pos.x) / (2.0f * pi);
            float v = 0.5f + asin(glm::clamp(pos.y, -1.0f, 1.0f)) / pi;

            uv[j] = glm::vec2(u, v);

            pole[j] = (std::abs(pos.y) > 0.999999f);
        }

        // Fix the texture seam
        for (int j = 0; j < 3; j++) {
            if (pole[j]) {
                uv[j].x = uv[(j + 1) % 3].x;
            }
        }

        float minU = std::min(uv[0].x, std::min(uv[1].x, uv[2].x));
        float maxU = std::max(uv[0].x, std::max(uv[1].x, uv[2].x));

        if (maxU - minU > 0.5f) {
            for (int j = 0; j < 3; j++) {
                if (uv[j].x < 0.5f) {
                    uv[j].x += 1.0f;
                }
            }
        }

        // Fix texture coordinates at the poles
        for (int j = 0; j < 3; j++) {
            if (pole[j]) {
                uv[j].x = (uv[(j + 1) % 3].x +
                        uv[(j + 2) % 3].x) / 2.0f;
            }
        }

        // Store position, normal, and texture coordinates
        for (int j = 0; j < 3; j++) {

            size_t index = i + j * 6;

            for (int k = 0; k < 6; k++) {
                texturedVertices.push_back(vertices[index + k]);
            }

            texturedVertices.push_back(uv[j].x);
            texturedVertices.push_back(uv[j].y);
        }
    }

    return texturedVertices;
}

using json = nlohmann::json;
struct Material {
    glm::vec3 kd, ka, ks;
    float exponent;
    std::string texturePath;
    float textureScale = 1.0f;
};
struct Orbit {
    glm::vec3 pivot, axis;
    float angle, speed;
};
struct Sphere {
    std::string name;
    glm::vec3 center;
    float radius;
    Material material;

    glm::vec3 scale{1.0f};
    glm::vec3 velocity{0.0f};
    glm::vec3 initPos{0.0f};
    int orbit = -1;

    float rotation = 0.0f;
    bool launchable = false;
};
struct TriangleBatch {
    std::string name;
    Material material;
    int orbit = -1;
    std::vector<float> vertices; 
    GLuint vao = 0, vbo = 0;
    GLsizei vertexCount = 0;
};
struct Light {
    glm::vec3 position;
    glm::vec3 intensity;
};
struct SceneData {
    glm::vec3 eye, direction, lightPosition, lightIntensity;
    glm::vec3 background{0.02f, 0.02f, 0.025f}, ambient{1.0f};
    float planeWidth, focalLength, nearPlane, farPlane;
    int depth = 4;
    std::vector<Orbit> orbits;
    std::vector<Sphere> spheres;
    std::vector<TriangleBatch> triangles;
    std::vector<Light> lights;
};
float number(const json& j) {
    return j.get<float>();
}
glm::vec3 vector3(const json& j) {
    if (j.is_array()) {
        return glm::vec3(number(j[0]), number(j[1]), number(j[2]));
    }
    glm::vec3 v;
    std::istringstream in(j.get<std::string>());
    in >> v.x >> v.y >> v.z;
    return v;
}
std::string field(const json& j, const char* name, const char* alias,
                  const std::string& fallback = "") {
    return j.value(name, j.value(alias, fallback));
}

glm::vec2 vector2(const json& j) {
    if (j.is_array()) return glm::vec2(number(j.at(0)), number(j.at(1)));
    glm::vec2 v(0.0f);
    std::istringstream in(j.get<std::string>());
    in >> v.x >> v.y;
    return v;
}

// Resolve image paths relative to the scene JSON file.
std::string texturePath(const std::string& scene, const std::string& image) {
    if (image.empty() || image[0] == '/' || image[0] == '\\' ||
        (image.size() > 1 && image[1] == ':')) return image;
    auto slash = scene.find_last_of("/\\");
    return slash == std::string::npos ? image : scene.substr(0, slash + 1) + image;
}

GLuint loadTexture(const std::string& filename, bool spherical = false) {
    png::image<png::rgb_pixel> image;
    image.read(filename);
    const int width = static_cast<int>(image.get_width());
    const int height = static_cast<int>(image.get_height());
    std::vector<unsigned char> pixels;
    pixels.reserve(static_cast<size_t>(width) * height * 3);
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            auto pixel = image[y][x];
            pixels.insert(pixels.end(), {pixel.red, pixel.green, pixel.blue});
        }
    }
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, spherical ? GL_CLAMP_TO_EDGE : GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB,
                 GL_UNSIGNED_BYTE, pixels.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glBindTexture(GL_TEXTURE_2D, 0);
    return id;
}

// Project onto the dominant plane; adjacent coplanar triangles share UVs.
glm::vec2 planarUV(const glm::vec3& v, const glm::vec3& n) {
    glm::vec3 a = glm::abs(n);
    if (a.y >= a.x && a.y >= a.z) return glm::vec2(v.x, -v.z);
    if (a.x >= a.z) return glm::vec2(v.z, v.y);
    return glm::vec2(v.x, v.y);
}

SceneData loadScene(const std::string& filename) {
    std::ifstream input(filename);
    json root;
    input >> root;
    const json* sceneJson = &root;
    if (root.contains("scene")) {
        sceneJson = &root.at("scene");
    }
    const json& j = *sceneJson;
   
    OpenGLSceneData loadedScene;
    auto loader = std::make_shared<SceneLoader>(loadedScene);
    SceneParser_JSON parser(loader);

    parser.parseFileData(filename);
    SceneData out;
    if (j.contains("bgColor")) {
        out.background = vector3(j.at("bgColor"));
    } else {
        out.background = loadedScene.background;
    }
    if (j.contains("sceneParameters")) {
        const auto& p = j.at("sceneParameters");

        if (p.contains("ambientIntensity")) {
            out.ambient = vector3(p.at("ambientIntensity"));
        }
        out.depth = p.value("sphereDepth", 4);
    }
    const auto& c = j.at("camera").at(0);
    out.eye = loadedScene.cameras.front().position;
    out.direction = loadedScene.cameras.front().direction;
    out.planeWidth = loadedScene.cameras.front().planeWidth;
    out.focalLength = loadedScene.cameras.front().focalLength;
    out.nearPlane = number(c.value("nearPlane", json(0.1)));
    out.farPlane = number(c.value("farPlane", json(1000.0)));

    for (const auto& light : loadedScene.lights) {
        out.lights.push_back({
            light.position,
            light.intensity
        });
    }

    std::unordered_map<std::string, glm::vec3> ambientByName;
    std::unordered_map<std::string, json> rawMaterials;
    for (const auto& m : j.at("shader")) {
        rawMaterials[field(m, "name", "_name")] = m;
        if (m.contains("ambient")) {
            ambientByName[field(m, "name", "_name")] = vector3(m.at("ambient"));
        }
    }
    std::unordered_map<std::string, Material> materials;
    for (const auto& m : loadedScene.shaders) {
        const auto& type = m.type;
        Material material;
        material.kd = SceneLoader::convert(m.diffuse.data);
        if (ambientByName.count(m.name)) {
            material.ka = ambientByName.at(m.name);
        } else {
            material.ka = 0.05f * material.kd;
        }

        if (type == "BlinnPhong") {
            material.ks = SceneLoader::convert(m.specular.data);
            material.exponent = m.phongExp;
        } else {
            material.ks = glm::vec3(0);
            material.exponent = 1.0f;
        }
        const auto& name = m.name;
        const auto& raw = rawMaterials.at(name);
        material.texturePath = texturePath(filename, raw.value("texture", std::string()));
        material.textureScale = raw.value("textureScale", 1.0f);
        materials[name] = material;
    }
    std::unordered_map<std::string, int> orbitIndices;
    for (const auto& o : j.value("orbit", json::array())) {
        Orbit orbit;
        orbit.pivot = vector3(o.value("pivot", json::array({0,0,0})));
        orbit.axis = vector3(o.at("axis"));
        orbit.axis = glm::normalize(orbit.axis);
        orbit.angle = glm::radians(number(o.value("angleDegrees", json(0))));
        orbit.speed = glm::radians(number(o.value("speedDegrees", json(0))));
        const auto name = field(o, "name", "_name");
        orbitIndices[name] = static_cast<int>(out.orbits.size());
        out.orbits.push_back(orbit);
    }

    const json bindings = j.value("animation", json::object()).value("shapeOrbits", json::object());
    std::map<std::pair<std::string, int>, size_t> batchIndices;
    size_t triangleCount = 0;
    std::unordered_map<std::string, json> rawShapes;
    for (const auto& shape : j.at("shape"))
        rawShapes[field(shape, "name", "_name")] = shape;
    for (const auto& shape : loadedScene.shapes) {
        const auto& materialName = shape.shaderNameReference;
        int orbitIndex = -1;
        if (bindings.contains(shape.name)) {
            const auto name = bindings.at(shape.name).get<std::string>();
            orbitIndex = orbitIndices.at(name);
        }
        if (shape.type == "sphere") {
            Sphere sphere;

            sphere.name = shape.name;
            sphere.center = SceneLoader::convert(shape.center);
            sphere.initPos = sphere.center;
            sphere.radius = shape.radius;
            sphere.material = materials.at(materialName);
            sphere.orbit = orbitIndex;
            
            const auto& raw = rawShapes.at(shape.name);

            if (raw.contains("scale")) {
                sphere.scale = vector3(raw.at("scale"));
            }

            out.spheres.push_back(sphere);

        } else if (shape.type == "triangle") {
            const glm::vec3 v0 = SceneLoader::convert(shape.v0);
            const glm::vec3 v1 = SceneLoader::convert(shape.v1);
            const glm::vec3 v2 = SceneLoader::convert(shape.v2);
            const glm::dvec3 crossProduct = glm::cross(glm::dvec3(v1) - glm::dvec3(v0),
                                                      glm::dvec3(v2) - glm::dvec3(v0));
            const double areaSquared = glm::dot(crossProduct, crossProduct);
            const glm::vec3 normal(crossProduct / std::sqrt(areaSquared));
            const auto key = std::make_pair(
                shape.name == "aim_triangle" ? materialName + "#aim_triangle" : materialName,
                orbitIndex);
            if (!batchIndices.count(key)) {
                batchIndices.emplace(key, out.triangles.size());
                TriangleBatch batch;
                batch.material = materials.at(materialName);
                batch.orbit = orbitIndex;
                batch.name = shape.name;
                out.triangles.push_back(batch);
            }
            auto& vertices = out.triangles[batchIndices.at(key)].vertices;
            const auto& raw = rawShapes.at(shape.name);
            const glm::vec3 positions[] = {v0, v1, v2};
            const char* uvNames[] = {"uv0", "uv1", "uv2"};
            const bool explicitUV = raw.contains("uv0") && raw.contains("uv1") && raw.contains("uv2");
            for (int i = 0; i < 3; ++i) {
                const auto& v = positions[i];
                const glm::vec2 uv = explicitUV ? vector2(raw.at(uvNames[i])) : planarUV(v, normal);
                vertices.insert(vertices.end(), {v.x, v.y, v.z, normal.x, normal.y, normal.z, uv.x, uv.y});
            }
            ++triangleCount;
        }
    }
    std::cout << "Loaded " << out.spheres.size() << " spheres and " << triangleCount
              << " triangles in " << out.triangles.size() << " triangle batches.\n";
    return out;
}

int main(int argc, char* argv[])
{
    std::string filename = "silverLevelScene.json";
    if (argc == 3 && std::string(argv[1]) == "--input") {
        filename = argv[2];
    } else if (argc == 2) {
        filename = argv[1];
    }
    SceneData scene = loadScene(filename);

    glfwInit();

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    GLFWwindow* window = glfwCreateWindow(1000, 1000, "Silver Level", NULL, NULL);

    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;
    glewInit();

    const GLubyte* renderer = glGetString (GL_RENDERER);
    const GLubyte* version = glGetString (GL_VERSION);
    std::cout << "Renderer: " << renderer << std::endl;
    std::cout << "OpenGL version supported: " << version << std::endl;


    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glClearColor(scene.background.x, scene.background.y, scene.background.z, 1.0f);
    std::vector<float> sphereOfTriangles;
    if (!scene.spheres.empty()) {
        sphereOfTriangles = createSphere(scene.depth, 1.0f);
    }

    const GLsizei vertexCount = static_cast<GLsizei>(sphereOfTriangles.size() / 8);

    GLuint sphereVBO;
    glGenBuffers(1, &sphereVBO);
    glBindBuffer(GL_ARRAY_BUFFER, sphereVBO);

    GLuint sphereVAO;
    glGenVertexArrays(1, &sphereVAO);
    glBindVertexArray(sphereVAO);

    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(sphereOfTriangles.size() * sizeof(float)), sphereOfTriangles.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    sphereOfTriangles.clear();

    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, sphereVBO);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), 0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (GLvoid*)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), reinterpret_cast<void*>(6 * sizeof(float)));
    glBindVertexArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);

    for (auto& batch : scene.triangles) {
        batch.vertexCount = static_cast<GLsizei>(batch.vertices.size() / 8);
        glGenVertexArrays(1, &batch.vao);
        glGenBuffers(1, &batch.vbo);
        glBindVertexArray(batch.vao);
        glBindBuffer(GL_ARRAY_BUFFER, batch.vbo);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(batch.vertices.size() * sizeof(float)),
                     batch.vertices.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), nullptr);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float),
                              reinterpret_cast<void*>(3 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), reinterpret_cast<void*>(6 * sizeof(float)));
        std::vector<float>().swap(batch.vertices);
    }
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    sivelab::GLSLObject shader;

    shader.addShader( "test_vertexShader_PrepForPerFragmentTexture.glsl", sivelab::GLSLObject::VERTEX_SHADER);

    shader.addShader("test_fragmentShader_bp_texture.glsl", sivelab::GLSLObject::FRAGMENT_SHADER);

    shader.createProgram();

    // Shadow stuff
    sivelab::GLSLObject depthShader;
    depthShader.addShader("test_vertexShader_depth.glsl", sivelab::GLSLObject::VERTEX_SHADER);
    depthShader.addShader("test_fragmentShader_depth.glsl", sivelab::GLSLObject::FRAGMENT_SHADER);
    depthShader.createProgram();
    const GLint depthModelMatrixID = depthShader.createUniform("modelMatrix");
    const GLint depthLightSpaceMatrixID = depthShader.createUniform("lightSpaceMatrix");
    const GLint lightSpaceMatricesID = shader.createUniform("lightSpaceMatrices[0]");
    const GLint shadowMapsID = shader.createUniform("shadowMaps");
    const GLint receiveShadowsID = shader.createUniform("receiveShadows");

    const GLint projMatrixID = shader.createUniform("projMatrix");
    const GLint viewMatrixID = shader.createUniform("viewMatrix");
    const GLint modelMatrixID = shader.createUniform("modelMatrix");
    const GLint normalMatrixID = shader.createUniform("normalMatrix");

    const GLint numLightsID = shader.createUniform("numLights");

    const GLint lightPosWorldID = shader.createUniform("lightPosWorld[0]");

    const GLint lightIntensityID = shader.createUniform("lightIntensity[0]");

    const GLint IaID = shader.createUniform("Ia");
    const GLint kaID = shader.createUniform("ka");
    const GLint kdID = shader.createUniform("kd");
    const GLint ksID = shader.createUniform("ks");
    const GLint phongExpID = shader.createUniform("phongExp");

    const GLint textureUnitID = shader.createUniform("textureUnit");
    const GLint useTextureID = shader.createUniform("useTexture");
    const GLint textureScaleID = shader.createUniform("textureScale");
    std::unordered_map<std::string, GLuint> textures;
    auto cacheTexture = [&](const Material& material, bool spherical) {
        if (!material.texturePath.empty() && !textures.count(material.texturePath))
            textures.emplace(material.texturePath, loadTexture(material.texturePath, spherical));
    };
    for (const auto& sphere : scene.spheres) cacheTexture(sphere.material, true);
    for (const auto& batch : scene.triangles) cacheTexture(batch.material, false);
    auto bindMaterialTexture = [&](const Material& material) {
        const bool textured = !material.texturePath.empty();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textured ? textures.at(material.texturePath) : 0);
        glUniform1i(textureUnitID, 0);
        glUniform1i(useTextureID, textured ? 1 : 0);
        glUniform1f(textureScaleID, material.textureScale);
    };

    OpenGLCamera camera(scene.eye, scene.direction, glm::vec3(0,1,0),
                        scene.planeWidth, scene.focalLength, scene.nearPlane, scene.farPlane);

    const glm::vec3 dir = glm::normalize(scene.direction);
    camera.rotateView(glm::degrees(std::atan2(dir.z, dir.x)) + 90.0f,
                      glm::degrees(std::asin(glm::clamp(dir.y, -1.0f, 1.0f))));
    bool rotating = false;
    // const glm::vec4 lightPos(scene.lightPosition, 1.0f);

    const int numLights = static_cast<int> (std::min(scene.lights.size(), static_cast<size_t>(MAX_LIGHTS)));

    std::vector<glm::vec4> lightPositions;
    std::vector<glm::vec3> lightIntensities;

    for (int i = 0; i < numLights; i++) {

        lightPositions.push_back(
            glm::vec4(scene.lights[i].position, 1.0f)
        );

        lightIntensities.push_back(
            scene.lights[i].intensity
        );
    }

    // One depth texture array, one layer per light, and one reusable FBO.
    const GLsizei SHADOW_WIDTH = 4096; // 2048
    const GLsizei SHADOW_HEIGHT = 4096; // 2048
    GLuint shadowFBO = 0, shadowMaps = 0;
    glGenFramebuffers(1, &shadowFBO);
    glGenTextures(1, &shadowMaps);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D_ARRAY, shadowMaps);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT24,
                 SHADOW_WIDTH, SHADOW_HEIGHT, std::max(1, numLights),
                 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_NONE);
    const float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BORDER_COLOR, borderColor);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, shadowMaps, 0, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Shadow framebuffer is not complete" << std::endl;
        return EXIT_FAILURE;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
    glActiveTexture(GL_TEXTURE0);

    // Aim each stadium light at the center of the field. The light is static,
    // so these matrices can be calculated once, outside the rendering loop.
    std::vector<glm::mat4> lightSpaceMatrices(numLights);
    const glm::mat4 lightProjection = glm::perspective(
        glm::radians(120.0f), float(SHADOW_WIDTH) / float(SHADOW_HEIGHT),
        10.0f, 1200.0f); // 1.0f, 500.0f
    for (int i = 0; i < numLights; ++i) {
        const glm::vec3 position = scene.lights[i].position;
        glm::vec3 target(0.0f);
        if (glm::length(target - position) < 0.001f)
            target = position + glm::vec3(0.0f, -1.0f, 0.0f);
        const glm::vec3 direction = glm::normalize(target - position);
        const glm::vec3 up = std::abs(glm::dot(direction, glm::vec3(0,1,0))) > 0.99f
            ? glm::vec3(0,0,1) : glm::vec3(0,1,0);
        lightSpaceMatrices[i] = lightProjection * glm::lookAt(position, target, up);
    }

    // The sky and decorative lamp spheres should not block the stadium lights.
    auto sphereCastsShadow = [](const Sphere& sphere) {
        return sphere.name != "sky" && sphere.name.find("lamp") == std::string::npos;
    };
    auto triangleCastsShadow = [](const TriangleBatch& batch) {
        return batch.name != "aim_triangle";
    };

    double previousTime = glfwGetTime();

    //Mouse camera stuff
    double previousMouseX = 0.0;
    double previousMouseY = 0.0;
    bool firstMouse = true;
    bool mouseCaptured = true;

    const float mouseSensitivity = 0.1f;

    // football launch stuff
    const glm::vec3 gravity(0.0f, -9.18f, 0.0f);
    float launchSpeed = 30.0f;
    float launchAngle = glm::radians(40.0f);
    bool prevEnter = false;

    // Aiming Triangle
    float triangleTime = 0.0f;
    float triangleAngle = glm::radians(45.0f);
    float triangleSpeed = 1.5f;

    // cursor is hid and captured for unlimited movement
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();


        // Right-click releases the mouse
        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS && mouseCaptured) {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            mouseCaptured = false;
            firstMouse = true;
        }

        // Click inside the window to capture the mouse again
        if (!mouseCaptured && glfwGetWindowAttrib(window, GLFW_HOVERED) && glfwGetWindowAttrib(window, GLFW_FOCUSED) && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            mouseCaptured = true;
            firstMouse = true;
        }

        if (mouseCaptured && glfwGetWindowAttrib(window, GLFW_FOCUSED)) {
            double mouseX, mouseY;
            glfwGetCursorPos(window, &mouseX, &mouseY);

            if (firstMouse) {
                previousMouseX = mouseX;
                previousMouseY = mouseY;
                firstMouse = false;
            }

            const float mouseDeltaX = static_cast<float>(mouseX - previousMouseX);
            const float mouseDeltaY = static_cast<float>(previousMouseY - mouseY);

            previousMouseX = mouseX;
            previousMouseY = mouseY;

            camera.rotateView(mouseDeltaX * mouseSensitivity, mouseDeltaY * mouseSensitivity);
        } else {
            firstMouse = true;
        }

        const double currentTime = glfwGetTime();
        const float deltaTime = static_cast<float>(currentTime - previousTime);
        previousTime = currentTime;

        const float distance = 16.0f * deltaTime;

        triangleTime += deltaTime;

        float triangleA = triangleAngle * std::sin(triangleSpeed * triangleTime);

        bool enterPressed = glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS;

        if (enterPressed && !prevEnter) {

            for (auto& sphere : scene.spheres) {

                if (sphere.name == "football" && !sphere.launchable) {

                    sphere.center = sphere.initPos;

                    sphere.velocity = glm::vec3(
                        -launchSpeed * std::cos(launchAngle) * std::sin(triangleA),
                        launchSpeed * std::sin(launchAngle),
                        -launchSpeed * std::cos(launchAngle) * std::cos(triangleA)
                    );

                    sphere.rotation = 0.0f;
                    sphere.launchable = true;
                }
            }
        }

        prevEnter = enterPressed;

        // Update football position
        for (auto& sphere : scene.spheres) {

            if (sphere.name == "football" && sphere.launchable) {

                sphere.center += sphere.velocity * deltaTime
                    + 0.5f * gravity * deltaTime * deltaTime;

                sphere.velocity += gravity * deltaTime;

                sphere.rotation += 5.0f * deltaTime;

                // // collision
                // if ((sphere.center.y <= sphere.initPos.y &&
                //     sphere.velocity.y < 0.0f)) {

                //     sphere.center.y = sphere.initPos.y;
                //     sphere.velocity = glm::vec3(0.0f);
                //     sphere.rotation = 0.0f;
                //     sphere.launchable = false;
                // }
                // else if ((sphere.center.x >= -8 && sphere.center.x <= -10 || sphere.center.x == 9.0f) &&  sphere.velocity.y < 0.0f) {
                //     sphere.center.y = sphere.initPos.y;
                //     sphere.velocity = glm::vec3(0.0f);
                //     sphere.rotation = 0.0f;
                //     sphere.launchable = false;
                // }

                // Football collision radius (approximation)
                float r = sphere.radius;

                // Check height of uprights
                bool hitY =
                    sphere.center.y + r >= 10.5f &&
                    sphere.center.y - r <= 22.0f;

                // Check depth of goalpost
                bool hitZ =
                    sphere.center.z + r >= -60.25f &&
                    sphere.center.z - r <= -59.75f;

                // Left upright
                bool hitLeft =
                    sphere.center.x + r >= -9.5f &&
                    sphere.center.x - r <= -9.0f;

                // Right upright
                bool hitRight =
                    sphere.center.x + r >= 9.0f &&
                    sphere.center.x - r <= 9.5f;

                // Ground collision
                if (sphere.center.y <= sphere.initPos.y &&
                    sphere.velocity.y < 0.0f) {

                    sphere.center.y = sphere.initPos.y;
                    sphere.velocity = glm::vec3(0.0f);
                    sphere.rotation = 0.0f;
                    sphere.launchable = false;
                }

                // Upright collision
                else if ((hitLeft || hitRight) && hitY && hitZ) {

                    sphere.velocity.z *= -0.5f;

                    std::cout << "HIT UPRIGHT!" << std::endl;
                }
            }
        }

        if (glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS) {

            for (auto& sphere : scene.spheres) {

                if (sphere.name == "football") {

                    sphere.center = sphere.initPos;
                    sphere.velocity = glm::vec3(0.0f);
                    sphere.rotation = 0.0f;
                    sphere.launchable = false;
                }
            }
            // Reset camera
            camera = OpenGLCamera(
                scene.eye,
                scene.direction,
                glm::vec3(0,1,0),
                scene.planeWidth,
                scene.focalLength,
                scene.nearPlane,
                scene.farPlane
            );

            const glm::vec3 dir = glm::normalize(scene.direction);

            camera.rotateView(
                glm::degrees(std::atan2(dir.z, dir.x)) + 90.0f,
                glm::degrees(std::asin(glm::clamp(dir.y, -1.0f, 1.0f)))
            );
        }

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
            camera.moveForward(distance);
        }

        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
            camera.moveForward(-distance);
        }

        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
            camera.moveRight(-distance);
        }

        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
            camera.moveRight(distance);
        }

        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
            camera.moveUp(distance);
        }        

        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) {
            camera.moveUp(-distance);
        }     

        // if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS && deltaTime > 0.0f) {
        //     std::cout << "fps: " << 1.0f / deltaTime << '\n';
        // }

        // if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        //     rotating = true;
        // }

        // if (glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS) {
        //     rotating = false;
        // }
        
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }

        if (rotating) {
            for (auto& orbit : scene.orbits) {
                orbit.angle = std::fmod(orbit.angle + orbit.speed * deltaTime, glm::radians(360.0f));
            }
        }

        int fbWidth, fbHeight;
        glfwGetFramebufferSize(window, &fbWidth, &fbHeight);

        if (fbWidth == 0 || fbHeight == 0) {
            glfwWaitEvents();
            previousTime = glfwGetTime();
            continue;
        }

        // PASS 1: render one depth layer from each light's perspective.
        // Unbind the array from its sampling unit before rendering into it.
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
        glActiveTexture(GL_TEXTURE0);
        if (numLights > 0) {
            glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
            glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
            depthShader.activate();
            for (int i = 0; i < numLights; ++i) {
                glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                                          shadowMaps, 0, i);
                glClear(GL_DEPTH_BUFFER_BIT);
                glUniformMatrix4fv(depthLightSpaceMatrixID, 1, GL_FALSE,
                                   glm::value_ptr(lightSpaceMatrices[i]));
                glBindVertexArray(sphereVAO);
                for (const Sphere& sphere : scene.spheres) {
                    if (!sphereCastsShadow(sphere)) continue;
                    glm::mat4 model(1.0f);
                    if (sphere.orbit >= 0) {
                        const Orbit& orbit = scene.orbits[sphere.orbit];
                        model = glm::translate(model, orbit.pivot);
                        model = glm::rotate(model, orbit.angle, orbit.axis);
                        model = glm::translate(model, sphere.center - orbit.pivot);
                    } else {
                        model = glm::translate(model, sphere.center);
                    }
                    if (sphere.name == "football") {
                        model = glm::rotate(model, sphere.rotation, glm::vec3(1.0f, 0.0f, 0.0f));
                        model = glm::rotate(model, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
                    }

                    model = glm::scale(model, sphere.radius * sphere.scale);
                    glUniformMatrix4fv(depthModelMatrixID, 1, GL_FALSE, glm::value_ptr(model));
                    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
                }
                for (const auto& batch : scene.triangles) {
                    if (!triangleCastsShadow(batch)) continue;
                    glm::mat4 model(1.0f);
                    if (batch.orbit >= 0) {
                        const Orbit& orbit = scene.orbits[batch.orbit];
                        model = glm::translate(model, orbit.pivot);
                        model = glm::rotate(model, orbit.angle, orbit.axis);
                        model = glm::translate(model, -orbit.pivot);
                    }
                    if (batch.name == "aim_triangle") {
                        model = glm::rotate(model, triangleA, glm::vec3(0.0f,0.0f, 1.0f));
                    }
                    glUniformMatrix4fv(depthModelMatrixID, 1, GL_FALSE, glm::value_ptr(model));
                    glBindVertexArray(batch.vao);
                    glDrawArrays(GL_TRIANGLES, 0, batch.vertexCount);
                }
            }
            glBindVertexArray(0);
            depthShader.deactivate();
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }

        // PASS 2: render the camera view using all light depth layers.
        glViewport(0, 0, fbWidth, fbHeight);

        const glm::mat4 projection = camera.getProjectionMatrix(fbWidth, fbHeight);
        const glm::mat4 view = camera.getViewMatrix();

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        shader.activate();
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D_ARRAY, shadowMaps);
        glUniform1i(shadowMapsID, 1);
        glActiveTexture(GL_TEXTURE0);
        if (numLights > 0) {
            glUniformMatrix4fv(lightSpaceMatricesID, numLights, GL_FALSE,
                               glm::value_ptr(lightSpaceMatrices[0]));
        }

        // Shared camera and lighting
        glUniformMatrix4fv(projMatrixID, 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(viewMatrixID, 1, GL_FALSE, glm::value_ptr(view));
        // glUniform4fv(lightPosWorldID, 1, glm::value_ptr(lightPos));
        // glUniform3fv(lightIntensityID, 1, glm::value_ptr(scene.lightIntensity));
        glUniform1i(numLightsID, numLights);

        if (numLights > 0) {

            glUniform4fv(
                lightPosWorldID,
                numLights,
                glm::value_ptr(lightPositions[0])
            );

            glUniform3fv(
                lightIntensityID,
                numLights,
                glm::value_ptr(lightIntensities[0])
            );
        }

        glUniform3fv(IaID, 1, glm::value_ptr(scene.ambient));

        glBindVertexArray(sphereVAO);
        for (const Sphere& sphere : scene.spheres) {
            glm::mat4 model(1.0f);
            if (sphere.orbit >= 0) {
                const Orbit& orbit = scene.orbits[sphere.orbit];
                model = glm::translate(model, orbit.pivot);
                model = glm::rotate(model, orbit.angle, orbit.axis);
                model = glm::translate(model, sphere.center - orbit.pivot);
            } else {
                model = glm::translate(model, sphere.center);
            }
            if (sphere.name == "football") {
                model = glm::rotate(model, sphere.rotation, glm::vec3(1.0f, 0.0f, 0.0f));
                model = glm::rotate(model, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            }

            model = glm::scale(model, sphere.radius * sphere.scale);

            const glm::mat4 normalMatrix = glm::transpose(glm::inverse(view * model));
            glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, glm::value_ptr(model));
            glUniformMatrix4fv(normalMatrixID, 1, GL_FALSE, glm::value_ptr(normalMatrix));
            glUniform3fv(kdID, 1, glm::value_ptr(sphere.material.kd));
            glUniform3fv(kaID, 1, glm::value_ptr(sphere.material.ka));
            glUniform3fv(ksID, 1, glm::value_ptr(sphere.material.ks));
            glUniform1f(phongExpID, sphere.material.exponent);
            glUniform1i(receiveShadowsID, sphereCastsShadow(sphere) ? 1 : 0);
            bindMaterialTexture(sphere.material);
            glDrawArrays(GL_TRIANGLES, 0, vertexCount);
        }

        for (const auto& batch : scene.triangles) {
            glm::mat4 model(1.0f);
            if (batch.orbit >= 0) {
                const Orbit& orbit = scene.orbits[batch.orbit];
                model = glm::translate(model, orbit.pivot);
                model = glm::rotate(model, orbit.angle, orbit.axis);
                model = glm::translate(model, -orbit.pivot);
            }
            if (batch.name == "aim_triangle") {
                model = glm::rotate(model, triangleA, glm::vec3(0.0f,0.0f, 1.0f));
            }
            const glm::mat4 normalMatrix = glm::transpose(glm::inverse(view * model));
            glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, glm::value_ptr(model));
            glUniformMatrix4fv(normalMatrixID, 1, GL_FALSE, glm::value_ptr(normalMatrix));
            glUniform3fv(kdID, 1, glm::value_ptr(batch.material.kd));
            glUniform3fv(kaID, 1, glm::value_ptr(batch.material.ka));
            glUniform3fv(ksID, 1, glm::value_ptr(batch.material.ks));
            glUniform1f(phongExpID, batch.material.exponent);
            glUniform1i(receiveShadowsID, triangleCastsShadow(batch) ? 1 : 0);
            bindMaterialTexture(batch.material);
            glBindVertexArray(batch.vao);
            glDrawArrays(GL_TRIANGLES, 0, batch.vertexCount);
        }

        glBindVertexArray(0);

        shader.deactivate();
        glfwSwapBuffers(window);
    }

    for (const auto& batch : scene.triangles) {
        glDeleteVertexArrays(1, &batch.vao);
        glDeleteBuffers(1, &batch.vbo);
    }
    glDeleteVertexArrays(1, &sphereVAO);
    glDeleteBuffers(1, &sphereVBO);


    

    glDeleteFramebuffers(1, &shadowFBO);
    glDeleteTextures(1, &shadowMaps);
    for (const auto& entry : textures) glDeleteTextures(1, &entry.second);
    glfwDestroyWindow(window);
    glfwTerminate();

    return EXIT_SUCCESS;
}
