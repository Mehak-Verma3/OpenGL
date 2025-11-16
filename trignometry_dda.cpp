#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <iostream>
#include <limits> // Required for input validation
#include <cmath>  // For sin(), cos(), round()

// Define M_PI if not defined by cmath (it's not standard C++)
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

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
 * @brief Generates a list of vertex coordinates using the Trigonometric Circle Algorithm.
 * * @param xc Center X coordinate
 * @param yc Center Y coordinate
 * @param r Radius
 * @return std::vector<float> A flat list of [x1_norm, y1_norm, x2_norm, y2_norm, ...]
 */
std::vector<float> trigCircle(int xc, int yc, int r)
{
    std::vector<float> points;

    // Loop from 0 to 360 degrees
    for (int angle = 0; angle <= 360; angle++) {
        // Convert angle to radians
        float rad = angle * (M_PI / 180.0f);

        // Calculate (x, y) coordinates
        int x = std::round(xc + r * std::cos(rad));
        int y = std::round(yc + r * std::sin(rad));

        // Add the normalized point
        points.push_back(normalizeX(x));
        points.push_back(normalizeY(y));
    }

    return points;
}

// GLFW callback for when the window is resized
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// --- Shader Source Code ---

// Vertex Shader: Positions the vertices
const char* vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec2 aPos;
    
    void main()
    {
        // Pass the 2D position directly to the output
        gl_Position = vec4(aPos.x, aPos.y, 0.0, 1.0);
    }
)";

// Fragment Shader: Colors the pixels
const char* fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    
    void main()
    {
        // Set the color of the line to white
        FragColor = vec4(1.0f, 1.0f, 1.0f, 1.0f);
    }
)";


int main()
{
    // --- 1. Get User Input ---
    int xc, yc, r;
    
    std::cout << "Enter center coordinates (xc yc): ";
    while (!(std::cin >> xc >> yc)) {
        std::cout << "Invalid input. Please enter two numbers: ";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
    
    std::cout << "Enter radius (r): ";
    while (!(std::cin >> r) || r < 0) {
        std::cout << "Invalid input. Please enter a positive number: ";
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

    GLFWwindow* window = glfwCreateWindow(800, 600, "Trigonometric Circle Algorithm", NULL, NULL);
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
    // Check for vertex shader compile errors
    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    // Check for fragment shader compile errors
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    // Check for shader program linking errors
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }

    // Shaders are linked, we can delete them
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // --- 5. Generate and Buffer Vertex Data ---
    std::vector<float> circlePoints = trigCircle(xc, yc, r);

    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO); // Vertex Array Object
    glGenBuffers(1, &VBO);    // Vertex Buffer Object

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    
    // Upload vertex data to the GPU
    if (!circlePoints.empty()) {
        glBufferData(GL_ARRAY_BUFFER, circlePoints.size() * sizeof(float), circlePoints.data(), GL_STATIC_DRAW);
    }

    // Tell OpenGL how to read the vertex data
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Unbind VBO & VAO
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // --- 6. Render Loop ---
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f); // Dark grey background

    while (!glfwWindowShouldClose(window))
    {
        // Clear the screen
        glClear(GL_COLOR_BUFFER_BIT);

        // Use our shader program
        glUseProgram(shaderProgram);
        
        // Bind our vertex array
        glBindVertexArray(VAO);
        
        // Draw the circle
        if (!circlePoints.empty()) {
            // Draw a continuous, looping line
            glDrawArrays(GL_LINE_LOOP, 0, circlePoints.size() / 2);
        }

        // Swap buffers and poll for events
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