#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <limits>

// ============================================================
// Vertex
// ============================================================

struct Vertex
{
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
};

// ============================================================
// Global OpenGL objects
// ============================================================

std::vector<Vertex> vertices;
std::vector<unsigned int> indices;

GLuint VAO = 0;
GLuint VBO = 0;
GLuint EBO = 0;

GLuint shaderProgram = 0;

GLuint baseColorTex = 0;
GLuint normalTex = 0;

// ============================================================
// Camera
// ============================================================

float angleX = 0.0f;
float angleY = 0.0f;

float distance = 5.0f;

// Mouse state

double lastX = 0.0;
double lastY = 0.0;

bool firstMouse = true;
bool mousePressed = false;

// Window size

int windowWidth = 800;
int windowHeight = 600;

// ============================================================
// Shader source loader
// ============================================================

std::string loadShaderSource(const std::string& path)
{
    std::ifstream file(path);

    if (!file.is_open())
    {
        std::cerr
            << "Failed to open shader: "
            << path
            << '\n';

        return {};
    }

    std::stringstream ss;

    ss << file.rdbuf();

    return ss.str();
}

// ============================================================
// Compile shader
// ============================================================

GLuint compileShader(
    const std::string& src,
    GLenum type)
{
    GLuint shader = glCreateShader(type);

    const char* csrc = src.c_str();

    glShaderSource(
        shader,
        1,
        &csrc,
        nullptr
    );

    glCompileShader(shader);

    GLint success = 0;

    glGetShaderiv(
        shader,
        GL_COMPILE_STATUS,
        &success
    );

    if (!success)
    {
        char log[1024];

        glGetShaderInfoLog(
            shader,
            sizeof(log),
            nullptr,
            log
        );

        std::cerr
            << "Shader compile error:\n"
            << log
            << '\n';
    }

    return shader;
}

// ============================================================
// Create shader program
// ============================================================

GLuint createShaderProgram(
    const std::string& vertPath,
    const std::string& fragPath)
{
    std::string vertSource =
        loadShaderSource(vertPath);

    std::string fragSource =
        loadShaderSource(fragPath);

    if (vertSource.empty() || fragSource.empty())
    {
        return 0;
    }

    GLuint vert =
        compileShader(
            vertSource,
            GL_VERTEX_SHADER
        );

    GLuint frag =
        compileShader(
            fragSource,
            GL_FRAGMENT_SHADER
        );

    GLuint program =
        glCreateProgram();

    glAttachShader(program, vert);
    glAttachShader(program, frag);

    glLinkProgram(program);

    GLint success = 0;

    glGetProgramiv(
        program,
        GL_LINK_STATUS,
        &success
    );

    if (!success)
    {
        char log[1024];

        glGetProgramInfoLog(
            program,
            sizeof(log),
            nullptr,
            log
        );

        std::cerr
            << "Shader link error:\n"
            << log
            << '\n';
    }

    glDeleteShader(vert);
    glDeleteShader(frag);

    return program;
}

// ============================================================
// Load texture
// ============================================================

GLuint loadTexture(const std::string& path)
{
    int width = 0;
    int height = 0;
    int channels = 0;

    unsigned char* data =
        stbi_load(
            path.c_str(),
            &width,
            &height,
            &channels,
            0
        );

    if (!data)
    {
        std::cerr
            << "Failed to load texture: "
            << path
            << '\n';

        return 0;
    }

    GLenum format = GL_RGBA;

    if (channels == 1)
        format = GL_RED;
    else if (channels == 3)
        format = GL_RGB;
    else if (channels == 4)
        format = GL_RGBA;

    GLuint texture = 0;

    glGenTextures(
        1,
        &texture
    );

    glBindTexture(
        GL_TEXTURE_2D,
        texture
    );

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        format,
        width,
        height,
        0,
        format,
        GL_UNSIGNED_BYTE,
        data
    );

    glGenerateMipmap(
        GL_TEXTURE_2D
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_REPEAT
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_REPEAT
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR_MIPMAP_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    glBindTexture(
        GL_TEXTURE_2D,
        0
    );

    stbi_image_free(data);

    return texture;
}

// ============================================================
// Normalize model
// ============================================================

void normalizeModel()
{
    if (vertices.empty())
        return;

    glm::vec3 minV(
        std::numeric_limits<float>::max()
    );

    glm::vec3 maxV(
        std::numeric_limits<float>::lowest()
    );

    for (const auto& vertex : vertices)
    {
        minV =
            glm::min(
                minV,
                vertex.position
            );

        maxV =
            glm::max(
                maxV,
                vertex.position
            );
    }

    glm::vec3 center =
        (minV + maxV) * 0.5f;

    glm::vec3 diff =
        maxV - minV;

    float maxDimension =
        std::max(
            {
                diff.x,
                diff.y,
                diff.z
            }
        );

    if (maxDimension <= 0.0f)
        return;

    float scale =
        2.0f / maxDimension;

    for (auto& vertex : vertices)
    {
        vertex.position =
            (vertex.position - center)
            * scale;
    }
}

// ============================================================
// Load model
// ============================================================

void loadModel(
    const std::string& path)
{
    Assimp::Importer importer;

    const aiScene* scene =
        importer.ReadFile(
            path,
            aiProcess_Triangulate |
            aiProcess_FlipUVs |
            aiProcess_GenNormals
        );

    if (
        !scene ||
        !scene->HasMeshes()
    )
    {
        std::cerr
            << "Failed to load model: "
            << path
            << '\n';

        if (importer.GetErrorString())
        {
            std::cerr
                << importer.GetErrorString()
                << '\n';
        }

        return;
    }

    // --------------------------------------------------------
    // Load meshes
    // --------------------------------------------------------

    for (
        unsigned int m = 0;
        m < scene->mNumMeshes;
        ++m)
    {
        aiMesh* mesh =
            scene->mMeshes[m];

        unsigned int vertexOffset =
            static_cast<unsigned int>(
                vertices.size()
            );

        // ----------------------------------------------------
        // Vertices
        // ----------------------------------------------------

        for (
            unsigned int i = 0;
            i < mesh->mNumVertices;
            ++i)
        {
            Vertex vertex;

            vertex.position =
                glm::vec3(
                    mesh->mVertices[i].x,
                    mesh->mVertices[i].y,
                    mesh->mVertices[i].z
                );

            vertex.normal =
                glm::vec3(
                    mesh->mNormals[i].x,
                    mesh->mNormals[i].y,
                    mesh->mNormals[i].z
                );

            if (
                mesh->HasTextureCoords(0)
            )
            {
                vertex.texCoord =
                    glm::vec2(
                        mesh->mTextureCoords[0][i].x,
                        mesh->mTextureCoords[0][i].y
                    );
            }
            else
            {
                vertex.texCoord =
                    glm::vec2(0.0f);
            }

            vertices.push_back(vertex);
        }

        // ----------------------------------------------------
        // Indices
        // ----------------------------------------------------

        for (
            unsigned int i = 0;
            i < mesh->mNumFaces;
            ++i)
        {
            const aiFace& face =
                mesh->mFaces[i];

            for (
                unsigned int j = 0;
                j < face.mNumIndices;
                ++j)
            {
                indices.push_back(
                    vertexOffset +
                    face.mIndices[j]
                );
            }
        }

        // ----------------------------------------------------
        // Material
        // ----------------------------------------------------

        if (
            scene->HasMaterials() &&
            mesh->mMaterialIndex <
                scene->mNumMaterials
        )
        {
            aiMaterial* material =
                scene->mMaterials[
                    mesh->mMaterialIndex
                ];

            aiString texturePath;

            if (
                material->GetTexture(
                    aiTextureType_BASE_COLOR,
                    0,
                    &texturePath
                ) == AI_SUCCESS
            )
            {
                baseColorTex =
                    loadTexture(
                        "assets/Soldier/" +
                        std::string(
                            texturePath.C_Str()
                        )
                    );
            }
            else if (
                material->GetTexture(
                    aiTextureType_DIFFUSE,
                    0,
                    &texturePath
                ) == AI_SUCCESS
            )
            {
                baseColorTex =
                    loadTexture(
                        "assets/Soldier/" +
                        std::string(
                            texturePath.C_Str()
                        )
                    );
            }

            if (
                material->GetTexture(
                    aiTextureType_NORMALS,
                    0,
                    &texturePath
                ) == AI_SUCCESS
            )
            {
                normalTex =
                    loadTexture(
                        "assets/Soldier/" +
                        std::string(
                            texturePath.C_Str()
                        )
                    );
            }
        }
    }

    // --------------------------------------------------------
    // Normalize
    // --------------------------------------------------------

    normalizeModel();

    // --------------------------------------------------------
    // OpenGL buffers
    // --------------------------------------------------------

    glGenVertexArrays(
        1,
        &VAO
    );

    glGenBuffers(
        1,
        &VBO
    );

    glGenBuffers(
        1,
        &EBO
    );

    glBindVertexArray(VAO);

    // Vertex buffer

    glBindBuffer(
        GL_ARRAY_BUFFER,
        VBO
    );

    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(Vertex),
        vertices.data(),
        GL_STATIC_DRAW
    );

    // Index buffer

    glBindBuffer(
        GL_ELEMENT_ARRAY_BUFFER,
        EBO
    );

    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        indices.size() *
            sizeof(unsigned int),
        indices.data(),
        GL_STATIC_DRAW
    );

    // Position

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(
            offsetof(Vertex, position)
        )
    );

    glEnableVertexAttribArray(0);

    // Normal

    glVertexAttribPointer(
        1,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(
            offsetof(Vertex, normal)
        )
    );

    glEnableVertexAttribArray(1);

    // Texture coordinate

    glVertexAttribPointer(
        2,
        2,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(
            offsetof(Vertex, texCoord)
        )
    );

    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    std::cout
        << "Model loaded.\n";

    std::cout
        << "Vertices: "
        << vertices.size()
        << '\n';

    std::cout
        << "Indices: "
        << indices.size()
        << '\n';
}

// ============================================================
// Display / Render
// ============================================================

void display()
{
    glClear(
        GL_COLOR_BUFFER_BIT |
        GL_DEPTH_BUFFER_BIT
    );

    glUseProgram(shaderProgram);

    // --------------------------------------------------------
    // Model
    // --------------------------------------------------------

    glm::mat4 model =
        glm::mat4(1.0f);

    model =
        glm::rotate(
            model,
            glm::radians(angleX),
            glm::vec3(0, 1, 0)
        );

    model =
        glm::rotate(
            model,
            glm::radians(angleY),
            glm::vec3(1, 0, 0)
        );

    // --------------------------------------------------------
    // Camera
    // --------------------------------------------------------

    glm::vec3 cameraPosition(
        0.0f,
        0.0f,
        distance
    );

    glm::mat4 view =
        glm::lookAt(
            cameraPosition,
            glm::vec3(0.0f),
            glm::vec3(
                0.0f,
                1.0f,
                0.0f
            )
        );

    // --------------------------------------------------------
    // Projection
    // --------------------------------------------------------

    float aspect =
        static_cast<float>(windowWidth) /
        static_cast<float>(
            std::max(windowHeight, 1)
        );

    glm::mat4 projection =
        glm::perspective(
            glm::radians(45.0f),
            aspect,
            0.1f,
            100.0f
        );

    // --------------------------------------------------------
    // Matrices
    // --------------------------------------------------------

    glUniformMatrix4fv(
        glGetUniformLocation(
            shaderProgram,
            "model"
        ),
        1,
        GL_FALSE,
        &model[0][0]
    );

    glUniformMatrix4fv(
        glGetUniformLocation(
            shaderProgram,
            "view"
        ),
        1,
        GL_FALSE,
        &view[0][0]
    );

    glUniformMatrix4fv(
        glGetUniformLocation(
            shaderProgram,
            "projection"
        ),
        1,
        GL_FALSE,
        &projection[0][0]
    );

    // --------------------------------------------------------
    // Lighting
    // --------------------------------------------------------

    glUniform3f(
        glGetUniformLocation(
            shaderProgram,
            "lightPos"
        ),
        5.0f,
        5.0f,
        5.0f
    );

    glUniform3f(
        glGetUniformLocation(
            shaderProgram,
            "viewPos"
        ),
        cameraPosition.x,
        cameraPosition.y,
        cameraPosition.z
    );

    glUniform3f(
        glGetUniformLocation(
            shaderProgram,
            "lightColor"
        ),
        1.0f,
        1.0f,
        1.0f
    );

    glUniform3f(
        glGetUniformLocation(
            shaderProgram,
            "objectColor"
        ),
        1.0f,
        1.0f,
        1.0f
    );

    // --------------------------------------------------------
    // Base color texture
    // --------------------------------------------------------

    glActiveTexture(GL_TEXTURE0);

    glBindTexture(
        GL_TEXTURE_2D,
        baseColorTex
    );

    glUniform1i(
        glGetUniformLocation(
            shaderProgram,
            "baseColorMap"
        ),
        0
    );

    // --------------------------------------------------------
    // Normal texture
    // --------------------------------------------------------

    glActiveTexture(GL_TEXTURE1);

    glBindTexture(
        GL_TEXTURE_2D,
        normalTex
    );

    glUniform1i(
        glGetUniformLocation(
            shaderProgram,
            "normalMap"
        ),
        1
    );

    // --------------------------------------------------------
    // Draw
    // --------------------------------------------------------

    glBindVertexArray(VAO);

    glDrawElements(
        GL_TRIANGLES,
        static_cast<GLsizei>(
            indices.size()
        ),
        GL_UNSIGNED_INT,
        nullptr
    );

    glBindVertexArray(0);
}

// ============================================================
// GLFW framebuffer resize callback
// ============================================================

void framebufferSizeCallback(
    GLFWwindow* window,
    int width,
    int height)
{
    windowWidth = width;
    windowHeight = height;

    glViewport(
        0,
        0,
        width,
        height
    );
}

// ============================================================
// Keyboard callback
// ============================================================

void keyCallback(
    GLFWwindow* window,
    int key,
    int scancode,
    int action,
    int mods)
{
    (void)scancode;
    (void)mods;

    if (
        key == GLFW_KEY_ESCAPE &&
        action == GLFW_PRESS
    )
    {
        glfwSetWindowShouldClose(
            window,
            GLFW_TRUE
        );
    }

    if (
        key == GLFW_KEY_W &&
        (action == GLFW_PRESS ||
         action == GLFW_REPEAT)
    )
    {
        distance -= 0.5f;

        if (distance < 1.0f)
            distance = 1.0f;
    }

    if (
        key == GLFW_KEY_S &&
        (action == GLFW_PRESS ||
         action == GLFW_REPEAT)
    )
    {
        distance += 0.5f;
    }
}

// ============================================================
// Mouse button callback
// ============================================================

void mouseButtonCallback(
    GLFWwindow* window,
    int button,
    int action,
    int mods)
{
    (void)window;
    (void)mods;

    if (button == GLFW_MOUSE_BUTTON_LEFT)
    {
        if (action == GLFW_PRESS)
        {
            mousePressed = true;
            firstMouse = true;
        }
        else if (action == GLFW_RELEASE)
        {
            mousePressed = false;
            firstMouse = true;
        }
    }
}

// ============================================================
// Mouse movement callback
// ============================================================

void cursorPositionCallback(
    GLFWwindow* window,
    double xpos,
    double ypos)
{
    (void)window;

    if (!mousePressed)
        return;

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;

        firstMouse = false;

        return;
    }

    float deltaX =
        static_cast<float>(
            xpos - lastX
        );

    float deltaY =
        static_cast<float>(
            ypos - lastY
        );

    angleX += deltaX;
    angleY += deltaY;

    // Prevent extreme vertical rotation

    angleY =
        std::clamp(
            angleY,
            -89.0f,
            89.0f
        );

    lastX = xpos;
    lastY = ypos;
}

// ============================================================
// Main
// ============================================================

int main()
{
    // ========================================================
    // GLFW initialization
    // ========================================================

    if (!glfwInit())
    {
        std::cerr
            << "Failed to initialize GLFW\n";

        return -1;
    }

    // ========================================================
    // OpenGL version
    // ========================================================

    glfwWindowHint(
        GLFW_CONTEXT_VERSION_MAJOR,
        3
    );

    glfwWindowHint(
        GLFW_CONTEXT_VERSION_MINOR,
        3
    );

    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE
    );

    // ========================================================
    // Create window
    // ========================================================

    GLFWwindow* window =
        glfwCreateWindow(
            windowWidth,
            windowHeight,
            "Modern OpenGL Model Viewer",
            nullptr,
            nullptr
        );

    if (!window)
    {
        std::cerr
            << "Failed to create GLFW window\n";

        glfwTerminate();

        return -1;
    }

    // ========================================================
    // Make OpenGL context current
    // ========================================================

    glfwMakeContextCurrent(window);

    // ========================================================
    // VSync
    // ========================================================

    glfwSwapInterval(1);

    // ========================================================
    // GLEW
    // ========================================================

    glewExperimental = GL_TRUE;

    GLenum glewStatus =
        glewInit();

    if (glewStatus != GLEW_OK)
    {
        std::cerr
            << "GLEW init failed: "
            << glewGetErrorString(
                glewStatus
            )
            << '\n';

        glfwDestroyWindow(window);
        glfwTerminate();

        return -1;
    }

    // GLEW can generate an error on
    // initialization in some configurations.

    glGetError();

    // ========================================================
    // Print OpenGL information
    // ========================================================

    std::cout
        << "OpenGL Version: "
        << glGetString(GL_VERSION)
        << '\n';

    std::cout
        << "GLSL Version: "
        << glGetString(
            GL_SHADING_LANGUAGE_VERSION
        )
        << '\n';

    std::cout
        << "GPU: "
        << glGetString(GL_RENDERER)
        << '\n';

    // ========================================================
    // OpenGL state
    // ========================================================

    glEnable(GL_DEPTH_TEST);

    // ========================================================
    // GLFW callbacks
    // ========================================================

    glfwSetFramebufferSizeCallback(
        window,
        framebufferSizeCallback
    );

    glfwSetKeyCallback(
        window,
        keyCallback
    );

    glfwSetMouseButtonCallback(
        window,
        mouseButtonCallback
    );

    glfwSetCursorPosCallback(
        window,
        cursorPositionCallback
    );

    // ========================================================
    // Shaders
    // ========================================================

    shaderProgram =
        createShaderProgram(
            "shaders/vertex_shader.glsl",
            "shaders/fragment_shader.glsl"
        );

    if (shaderProgram == 0)
    {
        glfwDestroyWindow(window);
        glfwTerminate();

        return -1;
    }

    // ========================================================
    // Load model
    // ========================================================

    loadModel(
        "assets/Soldier/Soldier.gltf"
    );

    if (VAO == 0 || indices.empty())
    {
        std::cerr
            << "Model contains no renderable geometry.\n";

        glfwDestroyWindow(window);
        glfwTerminate();

        return -1;
    }

    // ========================================================
    // Main loop
    // ========================================================

    while (
        !glfwWindowShouldClose(window)
    )
    {
        display();

        glfwSwapBuffers(window);

        glfwPollEvents();
    }

    // ========================================================
    // Cleanup
    // ========================================================

    if (baseColorTex != 0)
    {
        glDeleteTextures(
            1,
            &baseColorTex
        );
    }

    if (normalTex != 0)
    {
        glDeleteTextures(
            1,
            &normalTex
        );
    }

    if (VAO != 0)
    {
        glDeleteVertexArrays(
            1,
            &VAO
        );
    }

    if (VBO != 0)
    {
        glDeleteBuffers(
            1,
            &VBO
        );
    }

    if (EBO != 0)
    {
        glDeleteBuffers(
            1,
            &EBO
        );
    }

    if (shaderProgram != 0)
    {
        glDeleteProgram(
            shaderProgram
        );
    }

    // ========================================================
    // GLFW cleanup
    // ========================================================

    glfwDestroyWindow(window);

    glfwTerminate();

    return 0;
}