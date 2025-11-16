#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <iostream>
#include <limits> // Required for input validation
#include <cmath>  // For std::abs

/**
 * @brief Converts a screen X coordinate (e.g., 0 to 800) to
 * OpenGL's Normalized Device Coordinates (-1.0 to 1.0).
 */
float normalizeX(int x, int width = 800) {
    return (2.0f * x) / width - 1.0f;
}

/**
 * @brief Converts a screen Y coordinate (e.g., 0 to 600) to
 * OpenGL's Normalized Device Coordinates (-1.0 to 1.0).
 */
float normalizeY(int y, int height = 600) {
    return (2.0f * y) / height - 1.0f;
}

/**
 * @brief Generates points using the Integer DDA (Bresenham's) algorithm.
 * * This simple version assumes x1 < x2 and a shallow, positive slope (0 < m < 1).
 * * A full implementation would handle all 8 octants.
 * * @param x1 Starting x coordinate
 * @param y1 Starting y coordinate
 * @param x2 Ending x coordinate
 * @param y2 Ending y coordinate
 */
std::vector<float> integerDDALine(int x1, int y1, int x2, int y2)
{
    std::vector<float> points;

    int dx = x2 - x1;
    int dy = y2 - y1;

    // Initial decision parameter
    // P = 2*dy - dx
    int p = (2 * dy) - dx;

    int y = y1;
    // Iterate from x1 to x2
    for (int x = x1; x <= x2; x++) {
        // Add the current (x, y) point
        points.push_back(normalizeX(x)); 
        points.push_back(normalizeY(y)); 

        // Update the decision parameter
        if (p >= 0) {
            // Move to the next y pixel
            y++;
            // Update p: p = p + 2*dy - 2*dx
            p = p + (2 * dy) - (2 * dx);
        } else {
            // Keep the same y pixel
            // Update p: p = p + 2*dy
            p = p + (2 * dy);
        }
    }
    return points;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// --- Shader source code ---
const char* vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec2 aPos;
    
    void main()
    {
        gl_Position = vec4(aPos.x, aPos.y, 0.0, 1.0);
    }
)";

const char* fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    
    void main()
    {
        FragColor = vec4(1.0f, 1.0f, 1.0f, 1.0f);
    }
)";
// --- End Shader code ---


int main()
{
    // --- Get user input from the console ---
    int x1, y1, x2, y2;
    
    std::cout << "Enter coordinates of first point (x1 y1): ";
    while (!(std::cin >> x1 >> y1)) {
        std::cout << "Invalid input. Please enter two numbers separated by a space: ";
        std::cin.clear(); // Clear the error flag
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
    
    std::cout << "Enter coordinates of second point (x2 y2): ";
    while (!(std::cin >> x2 >> y2)) {
        std::cout << "Invalid input. Please enter two numbers separated by a space: ";
        std::cin.clear(); // Clear the error flag
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
    
    // Note: This simple version works best for x1 < x2 and dy < dx.
    // For a real-world app, you'd add logic to swap points or handle
    // different octants, but this shows the core integer algorithm.

    // --- Initialize GLFW ---
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }

    // --- Window and Context ---
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // For macOS

    GLFWwindow* window = glfwCreateWindow(800, 600, "Integer DDA (Bresenham's) Line", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // --- Load GLAD ---
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        return -1;
    }

    // --- Compile Shaders ---
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    // --- End Compile Shaders ---


    // --- Get Line Points ---
    std::vector<float> linePoints = integerDDALine(x1, y1, x2, y2);

    // --- Create VAO/VBO ---
    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    if (!linePoints.empty()) {
        glBufferData(GL_ARRAY_BUFFER, linePoints.size() * sizeof(float), linePoints.data(), GL_STATIC_DRAW);
    }

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // --- Render loop ---
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    while (!glfwWindowShouldClose(window))
    {
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);
        glBindVertexArray(VAO);
        
        if (!linePoints.empty()) {
            // Draw as a connected line
            glDrawArrays(GL_LINE_STRIP, 0, linePoints.size() / 2);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // --- Cleanup ---
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    return 0;
}