#pragma once
#include "OpenGL_error.h"

#if BUILD_OPENGL

#if !PLATFORM_WEB && !PLATFORM_ANDROID
#include <glad/glad.h>
#endif

#if USE_SDL2
#if PLATFORM_ANDROID
#include <SDL.h>
#include <GLES3/gl3.h>
#else
#include <SDL2/SDL.h>
#if PLATFORM_WEB
#include <GLES3/gl3.h>
#else
#include <GL/gl.h>
#endif
#endif
#elif USE_GLFW
#include <GLFW/glfw3.h>
#elif PLATFORM_WINDOWS
#include <GL/GL.h>
#undef min
#undef max
#elif PLATFORM_UNIX
#include <GL/gl.h>
#else
#error "Unsupported platform!"
#endif
#endif
