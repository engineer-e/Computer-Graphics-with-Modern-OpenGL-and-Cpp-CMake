#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <iostream>

int main()
{
    // --------------------------------------------------------
    // Initialize GLFW
    // --------------------------------------------------------

    if (!glfwInit())
    {
        std::cerr << "ERROR: Failed to initialize GLFW\n";
        return 1;
    }

    // --------------------------------------------------------
    // Request OpenGL 3.3 Core Profile
    // --------------------------------------------------------

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE
    );

    // --------------------------------------------------------
    // Create window
    // --------------------------------------------------------

    GLFWwindow* window = glfwCreateWindow(
        1280,
        720,
        "Computer Graphics",
        nullptr,
        nullptr
    );

    if (!window)
    {
        std::cerr << "ERROR: Failed to create GLFW window\n";

        glfwTerminate();

        return 1;
    }

    // --------------------------------------------------------
    // Make OpenGL context current
    // --------------------------------------------------------

    glfwMakeContextCurrent(window);

    // --------------------------------------------------------
    // Initialize GLEW
    // --------------------------------------------------------

    GLenum glewStatus = glewInit();

    if (glewStatus != GLEW_OK)
    {
        std::cerr
            << "ERROR: Failed to initialize GLEW: "
            << glewGetErrorString(glewStatus)
            << '\n';

        glfwDestroyWindow(window);
        glfwTerminate();

        return 1;
    }

    // --------------------------------------------------------
    // Print OpenGL information
    // --------------------------------------------------------

    std::cout
        << "OpenGL Version: "
        << glGetString(GL_VERSION)
        << '\n';

    std::cout
        << "GLSL Version: "
        << glGetString(GL_SHADING_LANGUAGE_VERSION)
        << '\n';

    std::cout
        << "Renderer: "
        << glGetString(GL_RENDERER)
        << '\n';

    // --------------------------------------------------------
    // Main loop
    // --------------------------------------------------------

    while (!glfwWindowShouldClose(window))
    {
        // Clear screen

        glClearColor(
            0.1f,
            0.1f,
            0.1f,
            1.0f
        );

        glClear(GL_COLOR_BUFFER_BIT);

        // Display rendered image

        glfwSwapBuffers(window);

        // Process keyboard/mouse/window events

        glfwPollEvents();
    }

    // --------------------------------------------------------
    // Cleanup
    // --------------------------------------------------------

    glfwDestroyWindow(window);

    glfwTerminate();

    return 0;
}