#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <iostream>

// --- Globals ---
// We use globals here to make them accessible from the mouse callback
// Storage for points
std::vector<float> insidePoints;
std::vector<float> outsidePoints;

// Define the clipping window (in screen coordinates)
const int CLIP_X_MIN = 200;
const int CLIP_Y_MIN = 150;
const int CLIP_X_MAX = 600;
const int CLIP_Y_MAX = 450;

// VBOs for our points (we need to update them)
GLuint insidePointsVBO, outsidePointsVBO;
// --- End Globals ---

/**
 * @brief Converts a screen X coordinate (e.g., 0 to 800) to
 * OpenGL's Normalized Device Coordinates (-1.0 to 1.0).
 */
float normalizeX(double x, int width = 800) {
    return (2.0f * (float)x) / width - 1.0f;
}

/**
 * @brief Converts a screen Y coordinate (e.g., 0 to 600) to
 * OpenGL's Normalized Device Coordinates (-1.0 to 1.0).
 * (Note: GLFW's (0,0) is top-left, so we invert Y for OpenGL's bottom-left)
 */
float normalizeY(double y, int height = 600) {
    // Invert Y coordinate
    float inverted_y = (float)height - (float)y;
    return (2.0f * inverted_y) / height - 1.0f;
}


/**
 * @brief Implements the Point Clipping algorithm.
 * @param x The screen X coordinate of the point.
 * @param y The screen Y coordinate of the point.
 * @param x_min Clipping window min X.
 * @param y_min Clipping window min Y.
 * @param x_max Clipping window max X.
 * @param y_max Clipping window max Y.
 * @return true if the point is INSIDE, false if OUTSIDE.
 */
bool isPointInside(int x, int y, int x_min, int y_min, int x_max, int y_max) {
    // Check if ALL four conditions are true
    return (x >= x_min &&
            x <= x_max &&
            y >= y_min &&
            y <= y_max);
}

/**
 * @brief GLFW callback for when the window is resized.
 */
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

/**
 * @brief GLFW callback for mouse button clicks.
 */
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);

        // We use (int) for pixel coordinates
        int screenX = (int)xpos;
        int screenY = (int)ypos; 

        // Get window size to normalize coordinates correctly
        int width, height;
        glfwGetWindowSize(window, &width, &height);
        
        // Normalize the coordinates for OpenGL drawing
        float normX = normalizeX(xpos, width);
        // GLFW's (0,0) is top-left, OpenGL's is bottom-left. We must flip!
        float normY = normalizeY(ypos, height); 

        // --- Run the clipping algorithm ---
        // Note: We use the *original* screen coordinates for the clipping logic
        // because our clipping window is defined in screen coordinates.
        if (isPointInside(screenX, screenY, CLIP_X_MIN, CLIP_Y_MIN, CLIP_X_MAX, CLIP_Y_MAX)) {
            // Point is INSIDE
            insidePoints.push_back(normX);
            insidePoints.push_back(normY);
            
            // Update the VBO
            glBindBuffer(GL_ARRAY_BUFFER, insidePointsVBO);
            glBufferData(GL_ARRAY_BUFFER, insidePoints.size() * sizeof(float), insidePoints.data(), GL_DYNAMIC_DRAW);
        } else {
            // Point is OUTSIDE
            outsidePoints.push_back(normX);
            outsidePoints.push_back(normY);

            // Update the VBO
            glBindBuffer(GL_ARRAY_BUFFER, outsidePointsVBO);
            glBufferData(GL_ARRAY_BUFFER, outsidePoints.size() * sizeof(float), outsidePoints.data(), GL_DYNAMIC_DRAW);
        }
    }
}


// --- Shader Source Code ---

// Vertex Shader: Same as before
const char* vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec2 aPos;
    
    void main()
    {
        gl_Position = vec4(aPos.x, aPos.y, 0.0, 1.0);
    }
)";

// Fragment Shader: CHANGED to accept a uniform color
const char* fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;

    // NEW: A variable we can set from our C++ code
    uniform vec3 u_Color; 
    
    void main()
    {
        // Set the color to the uniform value
        FragColor = vec4(u_Color, 1.0f);
    }
)";


int main()
{
    // --- 1. Initialize GLFW & Window ---
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // For macOS

    GLFWwindow* window = glfwCreateWindow(800, 600, "Point Clipping Demo (Click to Add Points)", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    
    // NEW: Set the mouse click callback
    glfwSetMouseButtonCallback(window, mouse_button_callback);

    // --- 2. Load GLAD ---
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        return -1;
    }

    // --- 3. Compile Shaders ---
    // (Shader error checking is included)
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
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
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    
    // NEW: Get the location of our uniform color
    GLint colorUniformLocation = glGetUniformLocation(shaderProgram, "u_Color");

    // --- 4. Setup Buffers (VAOs/VBOs) ---
    
    // 4.1. Clipping Rectangle
    float clipRectVertices[] = {
        normalizeX(CLIP_X_MIN), normalizeY(CLIP_Y_MIN), // Bottom-left
        normalizeX(CLIP_X_MAX), normalizeY(CLIP_Y_MIN), // Bottom-right
        normalizeX(CLIP_X_MAX), normalizeY(CLIP_Y_MAX), // Top-right
        normalizeX(CLIP_X_MIN), normalizeY(CLIP_Y_MAX)  // Top-left
    };
    GLuint clipRectVAO, clipRectVBO;
    glGenVertexArrays(1, &clipRectVAO);
    glGenBuffers(1, &clipRectVBO);
    glBindVertexArray(clipRectVAO);
    glBindBuffer(GL_ARRAY_BUFFER, clipRectVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(clipRectVertices), clipRectVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // 4.2. Inside Points
    GLuint insidePointsVAO;
    glGenVertexArrays(1, &insidePointsVAO);
    glGenBuffers(1, &insidePointsVBO);
    glBindVertexArray(insidePointsVAO);
    glBindBuffer(GL_ARRAY_BUFFER, insidePointsVBO);
    glBufferData(GL_ARRAY_BUFFER, 0, NULL, GL_DYNAMIC_DRAW); // Start empty
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // 4.3. Outside Points
    GLuint outsidePointsVAO;
    glGenVertexArrays(1, &outsidePointsVAO);
    glGenBuffers(1, &outsidePointsVBO);
    glBindVertexArray(outsidePointsVAO);
    glBindBuffer(GL_ARRAY_BUFFER, outsidePointsVBO);
    glBufferData(GL_ARRAY_BUFFER, 0, NULL, GL_DYNAMIC_DRAW); // Start empty
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Unbind all
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // --- 5. Render Loop ---
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    while (!glfwWindowShouldClose(window))
    {
        glClear(GL_COLOR_BUFFER_BIT);

        // Activate our shader
        glUseProgram(shaderProgram);

        // --- Draw 1: The Clipping Rectangle (Blue) ---
        glUniform3f(colorUniformLocation, 0.0f, 0.0f, 1.0f); // Set color to blue
        glBindVertexArray(clipRectVAO);
        glDrawArrays(GL_LINE_LOOP, 0, 4); // Draw 4 lines

        // --- Draw 2: The Inside Points (White) ---
        if (!insidePoints.empty()) {
            glUniform3f(colorUniformLocation, 1.0f, 1.0f, 1.0f); // Set color to white
            glBindVertexArray(insidePointsVAO);
            glPointSize(5.0f);
            glDrawArrays(GL_POINTS, 0, insidePoints.size() / 2);
        }

        // --- Draw 3: The Outside Points (Red) ---
        if (!outsidePoints.empty()) {
            glUniform3f(colorUniformLocation, 1.0f, 0.0f, 0.0f); // Set color to red
            glBindVertexArray(outsidePointsVAO);
            glPointSize(5.0f);
            glDrawArrays(GL_POINTS, 0, outsidePoints.size() / 2);
        }

        // Swap buffers and poll for events
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // --- 6. Cleanup ---
    glDeleteVertexArrays(1, &clipRectVAO);
    glDeleteVertexArrays(1, &insidePointsVAO);
    glDeleteVertexArrays(1, &outsidePointsVAO);
    glDeleteBuffers(1, &clipRectVBO);
    glDeleteBuffers(1, &insidePointsVBO);
    glDeleteBuffers(1, &outsidePointsVBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    
    return 0;
}