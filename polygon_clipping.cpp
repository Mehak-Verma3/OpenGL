#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <iostream>

// --- Globals ---
// A "Polygon" is just a list of 2D vertices
struct Point { double x, y; };
std::vector<Point> tempVertices; // For building a new polygon

// We store lists of polygons
std::vector<std::vector<Point>> unclippedPolygons;
std::vector<std::vector<Point>> clippedPolygons;

// VBOs and VAOs. We'll just re-buffer all polygons every time.
GLuint unclippedVAO, unclippedVBO;
GLuint clippedVAO, clippedVBO;
GLuint clipRectVAO, clipRectVBO;

// Clipping window (screen coordinates)
const int CLIP_X_MIN = 200;
const int CLIP_Y_MIN = 150;
const int CLIP_X_MAX = 600;
const int CLIP_Y_MAX = 450;
// --- End Globals ---

/**
 * @brief Converts a screen X coordinate to Normalized Device Coordinates.
 */
float normalizeX(double x, int width = 800) {
    return (2.0f * (float)x) / width - 1.0f;
}

/**
 * @brief Converts a screen Y coordinate to Normalized Device Coordinates.
 * (Inverts Y axis for OpenGL)
 */
float normalizeY(double y, int height = 600) {
    float inverted_y = (float)height - (float)y;
    return (2.0f * inverted_y) / height - 1.0f;
}


// --- Sutherland-Hodgman Algorithm ---

// A helper to check if a point is "inside" a single clipping edge
bool isInside(Point p, int edge) {
    switch (edge) {
        case 0: return p.x >= CLIP_X_MIN; // Left
        case 1: return p.x <= CLIP_X_MAX; // Right
        case 2: return p.y >= CLIP_Y_MIN; // Top (screen coords)
        case 3: return p.y <= CLIP_Y_MAX; // Bottom (screen coords)
        default: return false;
    }
}

// Calculates the intersection of a line segment with a clipping edge
Point intersect(Point p1, Point p2, int edge) {
    Point intersection = {0, 0};
    
    // Calculate slope (m)
    double m = (p2.y - p1.y) / (p2.x - p1.x);

    switch (edge) {
        case 0: // Left
            intersection.x = CLIP_X_MIN;
            intersection.y = p1.y + m * (CLIP_X_MIN - p1.x);
            break;
        case 1: // Right
            intersection.x = CLIP_X_MAX;
            intersection.y = p1.y + m * (CLIP_X_MAX - p1.x);
            break;
        case 2: // Top
            intersection.y = CLIP_Y_MIN;
            // Handle vertical line
            if (p1.x == p2.x) intersection.x = p1.x;
            else intersection.x = p1.x + (CLIP_Y_MIN - p1.y) / m;
            break;
        case 3: // Bottom
            intersection.y = CLIP_Y_MAX;
            // Handle vertical line
            if (p1.x == p2.x) intersection.x = p1.x;
            else intersection.x = p1.x + (CLIP_Y_MAX - p1.y) / m;
            break;
    }
    return intersection;
}

// Clips a subject polygon against a single infinite clipping edge
std::vector<Point> clipPolygonEdge(const std::vector<Point>& subjectPolygon, int edge) {
    std::vector<Point> outPolygon;
    if (subjectPolygon.empty()) return outPolygon;

    Point s = subjectPolygon.back(); // Start with the last vertex

    for (const Point& e : subjectPolygon) {
        bool s_inside = isInside(s, edge);
        bool e_inside = isInside(e, edge);

        if (s_inside && e_inside) {
            // Case 1: Both inside, add end point
            outPolygon.push_back(e);
        } else if (s_inside && !e_inside) {
            // Case 2: Leaving, add intersection
            outPolygon.push_back(intersect(s, e, edge));
        } else if (!s_inside && e_inside) {
            // Case 4: Entering, add intersection and end point
            outPolygon.push_back(intersect(s, e, edge));
            outPolygon.push_back(e);
        }
        // Case 3 (Both outside) is a no-op

        s = e; // Move to the next edge
    }
    return outPolygon;
}

// Main Sutherland-Hodgman function
std::vector<Point> sutherlandHodgmanClip(const std::vector<Point>& subjectPolygon) {
    // Clip against left edge
    std::vector<Point> outPolygon = clipPolygonEdge(subjectPolygon, 0);
    // Clip result against right edge
    outPolygon = clipPolygonEdge(outPolygon, 1);
    // Clip result against top edge (our Y is inverted)
    outPolygon = clipPolygonEdge(outPolygon, 2);
    // Clip result against bottom edge
    outPolygon = clipPolygonEdge(outPolygon, 3);
    return outPolygon;
}
// --- End Algorithm ---


/**
 * @brief GLFW callback for when the window is resized.
 */
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// Helper to convert all polygons into a single flat vertex buffer
std::vector<float> flattenPolygonsForRender(const std::vector<std::vector<Point>>& polygons, int width, int height) {
    std::vector<float> vertices;
    for (const auto& poly : polygons) {
        for (const auto& p : poly) {
            vertices.push_back(normalizeX(p.x, width));
            vertices.push_back(normalizeY(p.y, height));
        }
    }
    return vertices;
}


/**
 * @brief GLFW callback for mouse button clicks.
 */
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
    if (action == GLFW_PRESS) {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);

        if (button == GLFW_MOUSE_BUTTON_LEFT) {
            // Add vertex to temp polygon
            tempVertices.push_back({xpos, ypos});
        } else if (button == GLFW_MOUSE_BUTTON_RIGHT) {
            // Right-click: Finish polygon
            if (tempVertices.size() < 3) {
                tempVertices.clear(); // Not a polygon
                return;
            }

            // 1. Add to unclipped list
            unclippedPolygons.push_back(tempVertices);

            // 2. Run clipping algorithm
            std::vector<Point> clippedPoly = sutherlandHodgmanClip(tempVertices);
            if (!clippedPoly.empty()) {
                clippedPolygons.push_back(clippedPoly);
            }

            // 3. Clear temp vertices for next polygon
            tempVertices.clear();

            // 4. Update ALL VBOs
            int width, height;
            glfwGetWindowSize(window, &width, &height);

            std::vector<float> unclippedVerts = flattenPolygonsForRender(unclippedPolygons, width, height);
            glBindBuffer(GL_ARRAY_BUFFER, unclippedVBO);
            glBufferData(GL_ARRAY_BUFFER, unclippedVerts.size() * sizeof(float), unclippedVerts.data(), GL_DYNAMIC_DRAW);

            std::vector<float> clippedVerts = flattenPolygonsForRender(clippedPolygons, width, height);
            glBindBuffer(GL_ARRAY_BUFFER, clippedVBO);
            glBufferData(GL_ARRAY_BUFFER, clippedVerts.size() * sizeof(float), clippedVerts.data(), GL_DYNAMIC_DRAW);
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

    GLFWwindow* window = glfwCreateWindow(800, 600, "Polygon Clipping (Sutherland-Hodgman)", NULL, NULL);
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
    // (Error checking omitted)

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    // (Error checking omitted)

    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    // (Error checking omitted)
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
    glGenVertexArrays(1, &clipRectVAO);
    glGenBuffers(1, &clipRectVBO);
    glBindVertexArray(clipRectVAO);
    glBindBuffer(GL_ARRAY_BUFFER, clipRectVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(clipRectVertices), clipRectVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // 4.2. Unclipped Polygons (Red)
    glGenVertexArrays(1, &unclippedVAO);
    glGenBuffers(1, &unclippedVBO);
    glBindVertexArray(unclippedVAO);
    glBindBuffer(GL_ARRAY_BUFFER, unclippedVBO);
    glBufferData(GL_ARRAY_BUFFER, 0, NULL, GL_DYNAMIC_DRAW); // Start empty
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // 4.3. Clipped Polygons (White)
    glGenVertexArrays(1, &clippedVAO);
    glGenBuffers(1, &clippedVBO);
    glBindVertexArray(clippedVAO);
    glBindBuffer(GL_ARRAY_BUFFER, clippedVBO);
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
        glUniform3f(colorUniformLocation, 0.0f, 0.0f, 1.0f); // Blue
        glBindVertexArray(clipRectVAO);
        glDrawArrays(GL_LINE_LOOP, 0, 4); 

        // --- Draw 2: The Unclipped Polygons (Red) ---
        glUniform3f(colorUniformLocation, 1.0f, 0.0f, 0.0f); // Red
        glBindVertexArray(unclippedVAO);
        GLint offset = 0;
        for (const auto& poly : unclippedPolygons) {
            glDrawArrays(GL_LINE_LOOP, offset, poly.size());
            offset += poly.size();
        }

        // --- Draw 3: The Clipped Polygons (White) ---
        glUniform3f(colorUniformLocation, 1.0f, 1.0f, 1.0f); // White
        glBindVertexArray(clippedVAO);
        glLineWidth(2.0f);
        offset = 0;
        for (const auto& poly : clippedPolygons) {
            glDrawArrays(GL_LINE_LOOP, offset, poly.size());
            offset += poly.size();
        }
        glLineWidth(1.0f);

        // --- Draw 4: The temporary polygon being built
        if (!tempVertices.empty()) {
            // We need to re-buffer this every frame
            std::vector<float> tempVerts;
            int w, h;
            glfwGetWindowSize(window, &w, &h);
            for(const auto& p : tempVertices) {
                tempVerts.push_back(normalizeX(p.x, w));
                tempVerts.push_back(normalizeY(p.y, h));
            }
            glUniform3f(colorUniformLocation, 0.5f, 0.5f, 0.5f); // Grey
            glBindVertexArray(unclippedVAO); // just reuse this VAO
            glBindBuffer(GL_ARRAY_BUFFER, unclippedVBO); // reuse this VBO
            glBufferData(GL_ARRAY_BUFFER, tempVerts.size() * sizeof(float), tempVerts.data(), GL_DYNAMIC_DRAW);
            glDrawArrays(GL_LINE_STRIP, 0, tempVerts.size());
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // --- 6. Cleanup ---
    glDeleteVertexArrays(1, &clipRectVAO);
    glDeleteVertexArrays(1, &unclippedVAO);
    glDeleteVertexArrays(1, &clippedVAO);
    glDeleteBuffers(1, &clipRectVBO);
    glDeleteBuffers(1, &unclippedVBO);
    glDeleteBuffers(1, &clippedVBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    
    return 0;
}