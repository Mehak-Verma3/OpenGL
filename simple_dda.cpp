#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <iostream>
#include <limits> // Required for input validation
#include <cmath>  // For round() and fabs()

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
 * @brief Generates a list of vertex coordinates using the DDA line algorithm.
 * * @param x1 Starting X coordinate
 * @param y1 Starting Y coordinate
 * @param x2 Ending X coordinate
 * @param y2 Ending Y coordinate
 * @return std::vector<float> A flat list of [x1_norm, y1_norm, x2_norm, y2_norm, ...]
 */
std::vector<float> ddaLine(int x1, int y1, int x2, int y2)
{
    std::vector<float> points;

    int dx = x2 - x1;
    int dy = y2 - y1;

    // Determine the number of steps needed
    int steps;
    if (std::abs(dx) > std::abs(dy)) {
        steps = std::abs(dx);
    } else {
        steps = std::abs(dy);
    }

    // Handle single point case
    if (steps == 0) {
        points.push_back(normalizeX(x1));
        points.push_back(normalizeY(y1));
        return points;
    }

    // Calculate increments for x and y
    float x_inc = (float)dx / (float)steps;
    float y_inc = (float)dy / (float)steps;

    // Start at (x1, y1)
    float x = (float)x1;
    float y = (float)y1;

    // Loop for the number of steps, plotting each point
    for (int i = 0; i <= steps; i++) {
        // Add the normalized, rounded point to the list
        points.push_back(normalizeX(std::round(x)));
        points.push_back(normalizeY(std::round(y)));
        
        // Increment x and y
        x += x_inc;
        y += y_inc;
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

    GLFWwindow* window = glfwCreateWindow(800, 600, "DDA Line (OpenGL)", NULL, NULL);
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

    // Shaders are linked, we can delete them
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // --- 5. Generate and Buffer Vertex Data ---
    std::vector<float> linePoints = ddaLine(x1, y1, x2, y2);

    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO); // Vertex Array Object
    glGenBuffers(1, &VBO);    // Vertex Buffer Object

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    
    // Upload vertex data to the GPU
    if (!linePoints.empty()) {
        glBufferData(GL_ARRAY_BUFFER, linePoints.size() * sizeof(float), linePoints.data(), GL_STATIC_DRAW);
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
        
        // Make points larger so they are visible
        glPointSize(2.0f); 
        
        // Bind our vertex array
        glBindVertexArray(VAO);
        
        // Draw the line
        if (!linePoints.empty()) {
            // Draw the individual points calculated by DDA
            // glDrawArrays(GL_POINTS, 0, linePoints.size() / 2);
            
            // --- OR ---
            // Draw a solid, connected line
             glDrawArrays(GL_LINE_STRIP, 0, linePoints.size() / 2);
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