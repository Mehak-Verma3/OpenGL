#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <iostream>
#include <limits> // Required for input validation
#include <cmath>  // For round(), fabs(), min(), max()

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
 * @brief Generates a list of vertex coordinates using the Direct (y=mx+b) method.
 * * @param x1 Starting X coordinate
 * @param y1 Starting Y coordinate
 * @param x2 Ending X coordinate
 * @param y2 Ending Y coordinate
 * @return std::vector<float> A flat list of [x1_norm, y1_norm, x2_norm, y2_norm, ...]
 */
std::vector<float> directLine(int x1, int y1, int x2, int y2)
{
    std::vector<float> points;
    float dx = (float)x2 - (float)x1;
    float dy = (float)y2 - (float)y1;

    // Handle vertical line (dx == 0) to avoid division by zero
    if (dx == 0) {
        int y_start = std::min(y1, y2);
        int y_end = std::max(y1, y2);
        for (int y = y_start; y <= y_end; y++) {
            points.push_back(normalizeX(x1));
            points.push_back(normalizeY(y));
        }
        return points;
    }

    // Calculate slope (m) and y-intercept (b)
    float m = dy / dx;
    float b = (float)y1 - m * (float)x1;

    // Decide which axis to iterate along (the "dominant" axis)
    // If |m| <= 1 (shallow slope), iterate along x
    if (std::abs(m) <= 1.0f) {
        int x_start = std::min(x1, x2);
        int x_end = std::max(x1, x2);

        for (int x = x_start; x <= x_end; x++) {
            // y = mx + b
            float y = m * (float)x + b;
            points.push_back(normalizeX(x));
            points.push_back(normalizeY(std::round(y)));
        }
    }
    // If |m| > 1 (steep slope), iterate along y
    else {
        int y_start = std::min(y1, y2);
        int y_end = std::max(y1, y2);

        for (int y = y_start; y <= y_end; y++) {
            // x = (y - b) / m
            float x = ((float)y - b) / m;
            points.push_back(normalizeX(std::round(x)));
            points.push_back(normalizeY(y));
        }
    }
    
    return points;
}


// GLFW callback for when the window is resized
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// --- Shader Source Code ---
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


int main()
{
    // --- 1. Get User Input ---
    int x1, y1, x2, y2;
    
    std::cout << "Enter coordinates of first point (x1 y1): ";
    while (!(std::cin >> x1 >> y1)) {
        std::cout << "Invalid input. Please enter two numbers: ";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
    
    std::cout << "Enter coordinates of second point (x2 y2): ";
    while (!(std::cin >> x2 >> y2)) {
        std::cout << "Invalid input. Please enter two numbers: ";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    // --- 2. Initialize GLFW & Window ---
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }

    // Set OpenGL version to 3.3 Core Profile
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // Required for macOS

    // CHANGED: Updated window title
    GLFWwindow* window = glfwCreateWindow(800, 600, "Direct Line (y=mx+b) (OpenGL)", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // --- 3. Load GLAD ---
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        return -1;
    }

    // --- 4. Compile Shaders ---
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

    // --- 5. Generate and Buffer Vertex Data ---
    // CHANGED: Calling directLine
    std::vector<float> linePoints = directLine(x1, y1, x2, y2);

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

    // --- 6. Render Loop ---
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f); 

    while (!glfwWindowShouldClose(window))
    {
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);
        glPointSize(2.0f); 
        glBindVertexArray(VAO);
        
        if (!linePoints.empty()) {
            // Draw the individual points
            glDrawArrays(GL_POINTS, 0, linePoints.size() / 2);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // --- 7. Cleanup ---
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    
    return 0;
}