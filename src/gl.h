#pragma once
// Inclui as funções do OpenGL 3.3 (perfil core) de acordo com o sistema.
#if defined(__APPLE__)
    #define GL_SILENCE_DEPRECATION
    #include <OpenGL/gl3.h>
#elif defined(_WIN32)
    // No Windows as funções novas do OpenGL precisam de um loader. Gere o glad
    // (OpenGL 3.3 core) e coloque em deps/glad (ver README).
    #include <glad/glad.h>
#else
    #define GL_GLEXT_PROTOTYPES
    #include <GL/gl.h>
    #include <GL/glext.h>
#endif
