#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <iostream>
#include <cmath> // For std::abs

// --- Globals ---
std::vector<float> unclippedLines; // Stores original lines (red)
std::vector<float> clippedLines;   // Stores clipped lines (white)

// VBOs for our lines
GLuint unclippedLinesVBO, clippedLinesVBO;

// Clipping window (screen coordinates)
const int CLIP_X_MIN = 200;
const int CLIP_Y_MIN = 150;
const int CLIP_X_MAX = 600;
const int CLIP_Y_MAX = 450;

// State for line drawing
bool isFirstClick = true;
double firstClickX, firstClickY;

// Cohen-Sutherland Outcode Definitions
const int INSIDE = 0; // 0000
const int LEFT   = 1; // 0001
const int RIGHT  = 2; // 0010
const int BOTTOM = 4; // 0100
const int TOP    = 8; // 1000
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
 * @brief Computes the 4-bit outcode for a point (x, y)
 */
int computeOutcode(double x, double y) {
    int code = INSIDE; // Start assuming it's inside
    if (x < CLIP_X_MIN) code |= LEFT;
    else if (x > CLIP_X_MAX) code |= RIGHT;
    if (y < CLIP_Y_MIN) code |= BOTTOM; // Note: y is screen coords, so 0 is top
    else if (y > CLIP_Y_MAX) code |= TOP;
    return code;
}

/**
 * @brief Clips a line using the Cohen-Sutherland algorithm.
 * If the line is accepted, it adds the clipped coordinates to the
 * 'clippedLines' global vector.
 */
void cohenSutherlandClip(double x1, double y1, double x2, double y2) {
    // Compute outcodes for both endpoints
    int outcode1 = computeOutcode(x1, y1);
    int outcode2 = computeOutcode(x2, y2);
    bool accept = false;

    while (true) {
        if ((outcode1 | outcode2) == 0) {
            // Case 1: Trivial Accept
            // Both endpoints are inside the window
            accept = true;
            break;
        } else if ((outcode1 & outcode2) != 0) {
            // Case 2: Trivial Reject
            // Both endpoints are in the same outside region
            break;
        } else {
            // Case 3: Needs clipping
            double x = 0.0, y = 0.0;
            
            // Pick an endpoint that is outside
            int outcodeOut = (outcode1 != 0) ? outcode1 : outcode2;

            // Find the intersection point
            if (outcodeOut & TOP) {
                // Point is above, clip to top edge
                x = x1 + (x2 - x1) * (CLIP_Y_MAX - y1) / (y2 - y1);
                y = CLIP_Y_MAX;
            } else if (outcodeOut & BOTTOM) {
                // Point is below, clip to bottom edge
                x = x1 + (x2 - x1) * (CLIP_Y_MIN - y1) / (y2 - y1);
                y = CLIP_Y_MIN;
            } else if (outcodeOut & RIGHT) {
                // Point is to the right, clip to right edge
                y = y1 + (y2 - y1) * (CLIP_X_MAX - x1) / (x2 - x1);
                x = CLIP_X_MAX;
            } else if (outcodeOut & LEFT) {
                // Point is to the left, clip to left edge
                y = y1 + (y2 - y1) * (CLIP_X_MIN - x1) / (x2 - x1);
                x = CLIP_X_MIN;
            }

            // Now we move the "outside" point to the intersection point
            if (outcodeOut == outcode1) {
                x1 = x;
                y1 = y;
                outcode1 = computeOutcode(x1, y1); // Recompute outcode
            } else {
                x2 = x;
                y2 = y;
                outcode2 = computeOutcode(x2, y2); // Recompute outcode
            }
        }
    }

    if (accept) {
        // Line was accepted, add the (potentially) clipped line
        // to our vector for drawing.
        clippedLines.push_back(normalizeX(x1));
        clippedLines.push_back(normalizeY(y1));
        clippedLines.push_back(normalizeX(x2));
        clippedLines.push_back(normalizeY(y2));
    }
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

        if (isFirstClick) {
            firstClickX = xpos;
            firstClickY = ypos;
            isFirstClick = false;
        } else {
            // This is the second click, we have a line
            double secondClickX = xpos;
            double secondClickY = ypos;

            // 1. Add the full, unclipped line to the 'unclippedLines' list
            unclippedLines.push_back(normalizeX(firstClickX));
            unclippedLines.push_back(normalizeY(firstClickY));
            unclippedLines.push_back(normalizeX(secondClickX));
            unclippedLines.push_back(normalizeY(secondClickY));
            
            // 2. Run the clipping algorithm
            // We pass the *original screen coordinates*
            cohenSutherlandClip(firstClickX, firstClickY, secondClickX, secondClickY);

            // 3. Update VBOs
            glBindBuffer(GL_ARRAY_BUFFER, unclippedLinesVBO);
            glBufferData(GL_ARRAY_BUFFER, unclippedLines.size() * sizeof(float), unclippedLines.data(), GL_DYNAMIC_DRAW);
            
            glBindBuffer(GL_ARRAY_BUFFER, clippedLinesVBO);
            glBufferData(GL_ARRAY_BUFFER, clippedLines.size() * sizeof(float), clippedLines.data(), GL_DYNAMIC_DRAW);

            // Reset for the next line
            isFirstClick = true;
        }
    }
}


// --- Shader Source Code ---
const char* vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec2 aPos;
    void main() {
        gl_Position = vec4(aPos.x, aPos.y, 0.0, 1.0);
    }
)";

const char* fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    uniform vec3 u_Color; 
    void main() {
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

    GLFWwindow* window = glfwCreateWindow(800, 600, "Line Clipping (Cohen-Sutherland)", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);

    // --- 2. Load GLAD ---
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        return -1;
    }

    // --- 3. Compile Shaders ---
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    // (Error checking omitted for brevity, but recommended)

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    // (Error checking omitted for brevity, but recommended)

    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    // (Error checking omitted for brevity, but recommended)
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    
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

    // 4.2. Unclipped Lines (Red)
    GLuint unclippedLinesVAO;
    glGenVertexArrays(1, &unclippedLinesVAO);
    glGenBuffers(1, &unclippedLinesVBO);
    glBindVertexArray(unclippedLinesVAO);
    glBindBuffer(GL_ARRAY_BUFFER, unclippedLinesVBO);
    glBufferData(GL_ARRAY_BUFFER, 0, NULL, GL_DYNAMIC_DRAW); // Start empty
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // 4.3. Clipped Lines (White)
    GLuint clippedLinesVAO;
    glGenVertexArrays(1, &clippedLinesVAO);
    glGenBuffers(1, &clippedLinesVBO);
    glBindVertexArray(clippedLinesVAO);
    glBindBuffer(GL_ARRAY_BUFFER, clippedLinesVBO);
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
        glUseProgram(shaderProgram);

        // --- Draw 1: The Clipping Rectangle (Blue) ---
        glUniform3f(colorUniformLocation, 0.0f, 0.0f, 1.0f); // Set color to blue
        glBindVertexArray(clipRectVAO);
        glDrawArrays(GL_LINE_LOOP, 0, 4); 

        // --- Draw 2: The Unclipped Lines (Red) ---
        if (!unclippedLines.empty()) {
            glUniform3f(colorUniformLocation, 1.0f, 0.0f, 0.0f); // Set color to red
            glBindVertexArray(unclippedLinesVAO);
            glDrawArrays(GL_LINES, 0, unclippedLines.size() / 2);
        }

        // --- Draw 3: The Clipped Lines (White) ---
        if (!clippedLines.empty()) {
            glUniform3f(colorUniformLocation, 1.0f, 1.0f, 1.0f); // Set color to white
            glBindVertexArray(clippedLinesVAO);
            glLineWidth(2.0f); // Make clipped line thicker
            glDrawArrays(GL_LINES, 0, clippedLines.size() / 2);
            glLineWidth(1.0f); // Reset line width
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // --- 6. Cleanup ---
    glDeleteVertexArrays(1, &clipRectVAO);
    glDeleteVertexArrays(1, &unclippedLinesVAO);
    glDeleteVertexArrays(1, &clippedLinesVAO);
    glDeleteBuffers(1, &clipRectVBO);
    glDeleteBuffers(1, &unclippedLinesVBO);
    glDeleteBuffers(1, &clippedLinesVBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    
    return 0;
}