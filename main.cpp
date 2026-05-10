#define GL_SILENCE_DEPRECATION
#include <GL/glew.h>
#include <SDL3/SDL.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include <iostream>
#include <vector>

const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const int MAX_ITERATIONS = 100;

const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
out vec2 FragCoord;
void main() {
    gl_Position = vec4(aPos.x, aPos.y, 0.0, 1.0);
    FragCoord = aPos;
}
)";

const char* fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;
in vec2 FragCoord;

uniform float zoom;
uniform float pan_x;
uniform float pan_y;
uniform int max_iterations;
uniform vec2 resolution;

void main() {
    float aspect = resolution.y / resolution.x;
    float c_re = FragCoord.x * 2.0 / zoom + pan_x;
    // Invert y axis so panning works the same as before
    float c_im = -FragCoord.y * 2.0 * aspect / zoom + pan_y;

    float z_re = 0.0;
    float z_im = 0.0;
    int iterations = 0;
    
    while (z_re * z_re + z_im * z_im <= 4.0 && iterations < max_iterations) {
        float z_re_new = z_re * z_re - z_im * z_im + c_re;
        z_im = 2.0 * z_re * z_im + c_im;
        z_re = z_re_new;
        iterations++;
    }
    
    if (iterations == max_iterations) {
        FragColor = vec4(0.0, 0.0, 0.0, 1.0);
    } else {
        float r = float((iterations * 9) % 256) / 255.0;
        float g = float((iterations * 7) % 256) / 255.0;
        float b = float((iterations * 11) % 256) / 255.0;
        FragColor = vec4(r, g, b, 1.0);
    }
}
)";

GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    
    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Shader Compilation Error:\n" << infoLog << std::endl;
    }
    return shader;
}

int main(int argc, char* argv[]) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL_Init Error: " << SDL_GetError() << std::endl;
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);

    SDL_Window* window = SDL_CreateWindow("Mandelbrot Fractal (OpenGL)", 
                                          WINDOW_WIDTH, WINDOW_HEIGHT, 
                                          SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN);
    if (window == nullptr) {
        std::cerr << "SDL_CreateWindow Error: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return 1;
    }

    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (glContext == nullptr) {
        std::cerr << "SDL_GL_CreateContext Error: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    
    // Enable VSync
    SDL_GL_SetSwapInterval(1);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW" << std::endl;
        return 1;
    }

    // Compile and link shaders
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    
    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    
    GLint success;
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(shaderProgram, 512, nullptr, infoLog);
        std::cerr << "Shader Linking Error:\n" << infoLog << std::endl;
    }
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // Quad vertices
    float vertices[] = {
        // positions   
         1.0f,  1.0f,  // top right
         1.0f, -1.0f,  // bottom right
        -1.0f, -1.0f,  // bottom left
        -1.0f,  1.0f   // top left 
    };
    unsigned int indices[] = {
        0, 1, 3,  // first Triangle
        1, 2, 3   // second Triangle
    };

    GLuint VBO, VAO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    double zoom = 1.0;
    double pan_x = -0.5;
    double pan_y = 0.0;
    
    bool running = true;
    bool needs_render = true;
    SDL_Event event;

    // Get uniform locations
    GLint zoomLoc = glGetUniformLocation(shaderProgram, "zoom");
    GLint panXLoc = glGetUniformLocation(shaderProgram, "pan_x");
    GLint panYLoc = glGetUniformLocation(shaderProgram, "pan_y");
    GLint maxIterLoc = glGetUniformLocation(shaderProgram, "max_iterations");
    GLint resLoc = glGetUniformLocation(shaderProgram, "resolution");

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            if (event.type >= SDL_EVENT_WINDOW_FIRST && event.type <= SDL_EVENT_WINDOW_LAST) {
                needs_render = true;
            }
            if (event.type == SDL_EVENT_KEY_DOWN) {
                switch(event.key.key) {
                    case SDLK_ESCAPE:
                        running = false;
                        break;
                    case SDLK_UP:
                        pan_y -= 0.1 / zoom;
                        needs_render = true;
                        break;
                    case SDLK_DOWN:
                        pan_y += 0.1 / zoom;
                        needs_render = true;
                        break;
                    case SDLK_LEFT:
                        pan_x -= 0.1 / zoom;
                        needs_render = true;
                        break;
                    case SDLK_RIGHT:
                        pan_x += 0.1 / zoom;
                        needs_render = true;
                        break;
                    case SDLK_W:
                        zoom *= 1.5;
                        needs_render = true;
                        break;
                    case SDLK_S:
                        zoom /= 1.5;
                        needs_render = true;
                        break;
                }
            }
        }

        if (needs_render) {
            int width, height;
            SDL_GetWindowSizeInPixels(window, &width, &height);
            glViewport(0, 0, width, height);

            glClear(GL_COLOR_BUFFER_BIT);
            
            glUseProgram(shaderProgram);
            
            glUniform1f(zoomLoc, (float)zoom);
            glUniform1f(panXLoc, (float)pan_x);
            glUniform1f(panYLoc, (float)pan_y);
            glUniform1i(maxIterLoc, MAX_ITERATIONS);
            glUniform2f(resLoc, (float)width, (float)height);
            
            glBindVertexArray(VAO);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
            
            SDL_GL_SwapWindow(window);
            needs_render = false;
        } else {
            SDL_Delay(16);
        }
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);

    SDL_GL_DestroyContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
