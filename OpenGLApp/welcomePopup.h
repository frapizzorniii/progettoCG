#pragma once
#include "shader_s.h"
#include <glm/glm.hpp>
#include <string>
#include <vector>

struct GLFWwindow;

bool initPopup();
void RenderText(Shader& shader, std::string text, float x, float y, float scale, glm::vec3 color);
void openPopup(const std::vector<std::string>& lines);
bool isPopupOpen();
void checkPopupClose(GLFWwindow* window);
void drawPopup(int width, int height);