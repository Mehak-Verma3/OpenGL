#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <iostream>
#include <cmath> // For sin(), cos(), tan()

// --- Globals for Interaction ---
// We'll store our transformation state here
struct Vec3 { 
    float x, y, z; 

    // Helper functions
    float length() const {
        return std::sqrt(x*x + y*y + z*z);
    }
    Vec3 normalized() const {
        float len = length();
        if (len == 0.0f) return {0.0f, 0.0f, 0.0f};
        return {x / len, y / len, z / len};
    }
};

// Vector operations
Vec3 cross(const Vec3& a, const Vec3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}
float dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
Vec3 operator-(const Vec3& a, const Vec3& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}


Vec3 g_Rotation = {0.0f, 0.0f, 0.0f};
// --- End Globals ---


// --- Minimal 4x4 Matrix Struct ---
struct Mat4 {
    float elements[16]; // 4x4 = 16 elements, column-major

    Mat4() {
        // Default constructor is identity
        for(int i = 0; i < 16; i++) elements[i] = 0.0f;
        elements[0] = 1.0f;
        elements[5] = 1.0f;
        elements[10] = 1.0f;
        elements[15] = 1.0f;
    }

    static Mat4 identity() {
        return Mat4();
    }

    static Mat4 createTranslation(float tx, float ty, float tz) {
        Mat4 mat = identity();
        mat.elements[12] = tx; // [3,0]
        mat.elements[13] = ty; // [3,1]
        mat.elements[14] = tz; // [3,2]
        return mat;
    }

    static Mat4 createScale(float sx, float sy, float sz) {
        Mat4 mat = identity();
        mat.elements[0] = sx; // [0,0]
        mat.elements[5] = sy; // [1,1]
        mat.elements[10] = sz; // [2,2]
        return mat;
    }

    static Mat4 createRotationX(float angleRad) {
        Mat4 mat = identity();
        float c = std::cos(angleRad);
        float s = std::sin(angleRad);
        mat.elements[5] = c;
        mat.elements[6] = s;
        mat.elements[9] = -s;
        mat.elements[10] = c;
        return mat;
    }
    
    static Mat4 createRotationY(float angleRad) {
        Mat4 mat = identity();
        float c = std::cos(angleRad);
        float s = std::sin(angleRad);
        mat.elements[0] = c;
        mat.elements[2] = -s;
        mat.elements[8] = s;
        mat.elements[10] = c;
        return mat;
    }

    static Mat4 createRotationZ(float angleRad) {
        Mat4 mat = identity();
        float c = std::cos(angleRad);
        float s = std::sin(angleRad);
        mat.elements[0] = c;
        mat.elements[1] = s;
        mat.elements[4] = -s;
        mat.elements[5] = c;
        return mat;
    }

    // Creates a "look-at" view matrix
    static Mat4 createLookAt(const Vec3& eye, const Vec3& center, const Vec3& up) {
        Vec3 f = (center - eye).normalized();
        Vec3 s = cross(f, up).normalized();
        Vec3 u = cross(s, f);

        Mat4 mat = identity();
        mat.elements[0] = s.x;
        mat.elements[4] = s.y;
        mat.elements[8] = s.z;
        mat.elements[1] = u.x;
        mat.elements[5] = u.y;
        mat.elements[9] = u.z;
        mat.elements[2] = -f.x;
        mat.elements[6] = -f.y;
        mat.elements[10] = -f.z;
        mat.elements[12] = -dot(s, eye);
        mat.elements[13] = -dot(u, eye);
        mat.elements[14] = dot(f, eye);
        return mat;
    }

    // Creates a perspective projection matrix
    static Mat4 createPerspective(float fovRad, float aspectRatio, float near, float far) {
        Mat4 mat = Mat4::identity();
        float tanHalfFov = std::tan(fovRad / 2.0f);
        mat.elements[0] = 1.0f / (aspectRatio * tanHalfFov);
        mat.elements[5] = 1.0f / (tanHalfFov);
        mat.elements[10] = -(far + near) / (far - near);
        mat.elements[11] = -1.0f;
        mat.elements[14] = -(2.0f * far * near) / (far - near);
        mat.elements[15] = 0.0f; // Important: w = -z
        return mat;
    }


    Mat4 operator*(const Mat4& other) const {
        Mat4 result;
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                float sum = 0.0f;
                for (int i = 0; i < 4; ++i) {
                    sum += this->elements[i * 4 + row] * other.elements[col * 4 + i];
                }
                result.elements[col * 4 + row] = sum;
            }
        }
        return result;
    }
};
// --- End Minimal 4x4 Matrix Struct ---


/**
 * @brief GLFW callback for when the window is resized.
 */
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

/**
 * @brief GLFW callback for keyboard input.
 */
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action == GLFW_PRESS || action == GLFW_REPEAT) {
        switch (key) {
            // Rotation
            case GLFW_KEY_LEFT:
                g_Rotation.y -= 0.05f;
                break;
            case GLFW_KEY_RIGHT:
                g_Rotation.y += 0.05f;
                break;
            case GLFW_KEY_UP:
                g_Rotation.x -= 0.05f;
                break;
            case GLFW_KEY_DOWN:
                g_Rotation.x += 0.05f;
                break;
            case GLFW_KEY_Q:
                g_Rotation.z += 0.05f;
                break;
            case GLFW_KEY_E:
                g_Rotation.z -= 0.05f;
                break;
        }
    }
}


// --- Shader Source Code ---

// Vertex Shader: Applies 3D transformations
const char* vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;

    // NEW: Three matrices for 3D
    uniform mat4 u_Model;
    uniform mat4 u_View;
    uniform mat4 u_Projection;
    
    void main()
    {
        // Transform the 3D vertex
        gl_Position = u_Projection * u_View * u_Model * vec4(aPos, 1.0);
    }
)";

// Fragment Shader: Colors the pixels
const char* fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    
    void main()
    {
        // Set the color to white
        FragColor = vec4(1.0f, 1.0f, 1.0f, 1.0f);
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

    GLFWwindow* window = glfwCreateWindow(800, 600, "3D Transformations", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);

    // --- 2. Load GLAD ---
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        return -1;
    }

    // --- 3. Compile Shaders ---
    // (Shader error checking omitted for brevity)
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
    
    // NEW: Get the locations of our 3 new uniforms
    GLint modelLoc = glGetUniformLocation(shaderProgram, "u_Model");
    GLint viewLoc = glGetUniformLocation(shaderProgram, "u_View");
    GLint projLoc = glGetUniformLocation(shaderProgram, "u_Projection");

    // --- 4. Setup Buffers (A 3D Cube) ---
    float vertices[] = {
        // positions
        -0.5f, -0.5f, -0.5f,
         0.5f, -0.5f, -0.5f,
         0.5f,  0.5f, -0.5f,
        -0.5f,  0.5f, -0.5f,
        -0.5f, -0.5f,  0.5f,
         0.5f, -0.5f,  0.5f,
         0.5f,  0.5f,  0.5f,
        -0.5f,  0.5f,  0.5f
    };
    unsigned int indices[] = {
        0, 1, 3, 3, 1, 2, // Front face
        4, 5, 7, 7, 5, 6, // Back face
        3, 2, 7, 7, 2, 6, // Top face
        0, 1, 4, 4, 1, 5, // Bottom face
        0, 3, 4, 4, 3, 7, // Left face
        1, 2, 5, 5, 2, 6  // Right face
    };

    GLuint VAO, VBO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // Tell OpenGL how to read the vertex data (now vec3)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0); 
    glBindVertexArray(0); 

    // --- 5. Print Controls ---
    std::cout << "--- 3D Transformations Demo ---\n";
    std::cout << "Controls:\n";
    std::cout << "  Arrow Keys: Rotate (X/Y axis)\n";
    std::cout << "  Q / E Keys: Rotate (Z axis)\n";

    // --- 6. Render Loop ---
    
    // NEW: Enable the Depth Test!
    glEnable(GL_DEPTH_TEST);
    
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    while (!glfwWindowShouldClose(window))
    {
        // NEW: Clear the Depth Buffer
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shaderProgram);

        // --- Build & Send Matrices ---
        
        // 1. Model Matrix (Object's position, rotation, scale)
        // We rotate it based on user input
        Mat4 model = Mat4::identity();
        model = model * Mat4::createRotationX(g_Rotation.x);
        model = model * Mat4::createRotationY(g_Rotation.y);
        model = model * Mat4::createRotationZ(g_Rotation.z);

        // 2. View Matrix (Camera's position)
        // We'll place the camera at (0, 0, 3) looking at the origin
        Mat4 view = Mat4::createLookAt(
            {0.0f, 0.0f, 3.0f}, // Camera position (eye)
            {0.0f, 0.0f, 0.0f}, // Look at origin (center)
            {0.0f, 1.0f, 0.0f}  // Up direction
        );

        // 3. Projection Matrix (The "lens" of the camera)
        // 45-degree field-of-view, 800x600 aspect ratio, near/far clip
        Mat4 projection = Mat4::createPerspective(
            45.0f * (M_PI / 180.0f), // 45-degree FOV in radians
            800.0f / 600.0f,         // Aspect ratio
            0.1f,                    // Near clipping plane
            100.0f                   // Far clipping plane
        );

        // 4. Send all three matrices to the shader
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &model.elements[0]);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, &view.elements[0]);
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, &projection.elements[0]);

        // --- Draw the shape ---
        glBindVertexArray(VAO);
        // Draw 36 vertices (12 triangles)
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // --- 7. Cleanup ---
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    
    return 0;
}