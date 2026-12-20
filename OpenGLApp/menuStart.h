#pragma once

void initMenuStart();
void drawMenuStart(int width, int height);

struct GLFWwindow;

void checkExitButton(GLFWwindow* window);

void checkLeverClick(GLFWwindow* window);

bool isLeverFinished();