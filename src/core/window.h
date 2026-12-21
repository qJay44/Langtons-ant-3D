#ifndef WINDOW_H
#define WINDOW_H

typedef struct GLFWwindow GLFWwindow;

void windowErrorCallback(int code, const char* desc);
void windowKeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
void windowCursorPosCallback(GLFWwindow* window, double x, double y);
void windowFramebufferSizeCallback(GLFWwindow* window, int width, int height);

ivec2s windowGetSize(GLFWwindow* window);
vec2s windowGetSizef(GLFWwindow* window);
vec2s windowGetCenter(GLFWwindow* window);
vec2s windowGetMousePos(GLFWwindow* window);
float windowGetAspectRatio(GLFWwindow* window);

#endif

