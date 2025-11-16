#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <iostream>
#include <cmath> // For sin() and cos()

// --- Globals for Interaction ---
// We'll store our transformation state here
struct Vec2 { float x, y; };
Vec2 g_Translation = {0.0f, 0.0f};
float g_Scale = 1.0f;
float g_RotationRad = 0.0f;
// --- End Globals ---


// --- Minimal 4x4 Matrix Struct ---
// OpenGL uses column-major matrices
struct Mat4 {
    float elements[16]; // 4x4 = 16 elements

    // CHANGED: The constructor now *is* the identity matrix.
    // This breaks the recursion.
    Mat4() {
        // Set all to 0
        for(int i = 0; i < 16; i++) elements[i] = 0.0f;
        // Set diagonals to 1
        elements[0] = 1.0f; // [0,0]
        elements[5] = 1.0f; // [1,1]
        elements[10] = 1.0f; // [2,2]
        elements[15] = 1.0f; // [3,3]
    }

    // Creates an identity matrix
    // CHANGED: This just returns a new Mat4, which is identity
    static Mat4 identity() {
        return Mat4();
    }

    // Creates a 2D translation matrix
    static Mat4 createTranslation(float tx, float ty) {
        Mat4 mat = identity();
        mat.elements[12] = tx; // [3,0]
        mat.elements[13] = ty; // [3,1]
        return mat;
    }

    // Creates a 2D scaling matrix
    static Mat4 createScale(float sx, float sy) {
        Mat4 mat = identity();
        mat.elements[0] = sx; // [0,0]
        mat.elements[5] = sy; // [1,1]
        return mat;
    }

    // Creates a 2D rotation matrix (around the Z-axis)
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

    // Matrix multiplication
    Mat4 operator*(const Mat4& other) const {
        Mat4 result;
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                float sum = 0.0f;
                for (int i = 0; i < 4; ++i) {
                    // C[row, col] = A[row, i] * B[i, col]
                    // (with column-major indexing)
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
            // Translation
            case GLFW_KEY_LEFT:
                g_Translation.x -= 0.05f;
                break;
            case GLFW_KEY_RIGHT:
                g_Translation.x += 0.05f;
                break;
            case GLFW_KEY_UP:
                g_Translation.y += 0.05f;
                break;
            case GLFW_KEY_DOWN:
                g_Translation.y -= 0.05f;
                break;
            
            // Rotation
            case GLFW_KEY_Q:
                g_RotationRad += 0.1f;
                break;
            case GLFW_KEY_E:
                g_RotationRad -= 0.1f;
                break;
            
            // Scale
            case GLFW_KEY_W:
                g_Scale += 0.1f;
                break;
            case GLFW_KEY_S:
                g_Scale -= 0.1f;
                if (g_Scale < 0.1f) g_Scale = 0.1f; // Don't let it shrink to nothing
                break;
        }
    }
}


// --- Shader Source Code ---

// Vertex Shader: Applies the transformation matrix
const char* vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec2 aPos;

    // NEW: The 4x4 transformation matrix
    uniform mat4 u_Transform;
    
    void main()
    {
        // Transform the 2D vertex into a 4D clip-space position
        gl_Position = u_Transform * vec4(aPos, 0.0, 1.0);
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

    GLFWwindow* window = glfwCreateWindow(800, 600, "2D Transformations", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    
    // NEW: Set the key callback
    glfwSetKeyCallback(window, key_callback);

    // --- 2. Load GLAD ---
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        return -1;
    }

    // --- 3. Compile Shaders ---
    // (Shader error checking omitted for brevity, but recommended)
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    // NEW: Check for vertex shader compile errors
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
    // NEW: Check for fragment shader compile errors
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    // NEW: Check for shader program linking errors
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    
    // NEW: Get the location of our transformation matrix uniform
    GLint transformUniformLocation = glGetUniformLocation(shaderProgram, "u_Transform");

    // NEW: Add a check for the uniform location
    if (transformUniformLocation == -1) {
        std::cerr << "ERROR::SHADER::UNIFORM_NOT_FOUND: 'u_Transform'" << std::endl;
    }

    // --- 4. Setup Buffers (VAO/VBO/EBO) ---
    // A simple rectangle (quad)
    float vertices[] = {
        // positions
         0.25f,  0.25f, // 0: Top-right
         0.25f, -0.25f, // 1: Bottom-right
        -0.25f, -0.25f, // 2: Bottom-left
        -0.25f,  0.25f  // 3: Top-left
    };
    // An Element Buffer Object (EBO) tells OpenGL how to connect the vertices
    unsigned int indices[] = {
        0, 1, 3, // First triangle
        1, 2, 3  // Second triangle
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

    // Tell OpenGL how to read the vertex data
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Unbind VBO
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    // Unbind VAO (but not EBO, it's part of the VAO's state)
    glBindVertexArray(0);

    // --- 5. Print Controls ---
    std::cout << "--- 2D Transformations Demo ---\n";
    std::cout << "Controls:\n";
    std::cout << "  Arrow Keys: Translate (Move)\n";
    std::cout << "  W / S Keys: Scale (Zoom)\n";
    std::cout << "  Q / E Keys: Rotate\n";

    // --- 6. Render Loop ---
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    while (!glfwWindowShouldClose(window))
    {
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(shaderProgram);

        // --- NEW: Build and Send Transformation Matrix ---
        
        // 1. Create individual transformations
        Mat4 transMat = Mat4::createTranslation(g_Translation.x, g_Translation.y);
        Mat4 rotMat = Mat4::createRotationZ(g_RotationRad);
        Mat4 scaleMat = Mat4::createScale(g_Scale, g_Scale);

        // 2. Combine them. Order matters: Scale -> Rotate -> Translate
        Mat4 transform = transMat * rotMat * scaleMat;

        // 3. Send the final matrix to the shader
        glUniformMatrix4fv(transformUniformLocation, 1, GL_FALSE, &transform.elements[0]);

        // --- Draw the shape ---
        glBindVertexArray(VAO);
        // Draw 6 vertices, based on the EBO's indices
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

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