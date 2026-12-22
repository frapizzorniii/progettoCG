#include "menuStart.h"
#include "model.h"
#include "shader_s.h"
#include "stanza.h"
#include <GLFW/glfw3.h>
#include <irrKlang.h>

Model* base;
Model* leva;
Shader* leverShader;
Shader* menuShader;

extern irrklang::ISoundEngine* engine;

unsigned int titleTexture;
unsigned int titleVAO, titleVBO;

unsigned int scrittaTexture;
unsigned int scrittaVAO, scrittaVBO;

unsigned int exitTexture, exitVAO, exitVBO;

float leverAngle = 0.0f;
bool leverAnimating = false;
bool leverFinished = false;
double leverStartTime = 0.0;

bool exitHover = false;

void initMenuStart()
{
    base = new Model("resources/textures/base.obj");
    leva = new Model("resources/textures/leva.obj");

    leverShader = new Shader("lever.vs", "lever.fs");

    menuShader = new Shader("fotoMenu.vs", "fotoMenu.fs");
    titleTexture = TextureFromFile("nome.png", "resources/textures");

    float vertices[] = {
        -0.95f, 0.95f,    0.0f, 1.0f,
        -0.95f, 0.25f,    0.0f, 0.0f,
        -0.15f, 0.25f,    1.0f, 0.0f,

        -0.95f, 0.95f,    0.0f, 1.0f,
        -0.15f, 0.25f,    1.0f, 0.0f,
        -0.15f, 0.95f,    1.0f, 1.0f
    };

    glGenVertexArrays(1, &titleVAO);
    glGenBuffers(1, &titleVBO);

    glBindVertexArray(titleVAO);
    glBindBuffer(GL_ARRAY_BUFFER, titleVBO);

    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices),
        vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float),
        (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    scrittaTexture = TextureFromFile(
        "testo_chiaro.png", "resources/textures"
    );

    float scrittaVertices[] = {
        -0.42f, 0.88f,    0.0f, 1.0f,
        -0.42f, 0.80f,    0.0f, 0.0f,
         0.42f, 0.80f,    1.0f, 0.0f,

        -0.42f, 0.88f,    0.0f, 1.0f,
         0.42f, 0.80f,    1.0f, 0.0f,
         0.42f, 0.88f,    1.0f, 1.0f
    };

    glGenVertexArrays(1, &scrittaVAO);
    glGenBuffers(1, &scrittaVBO);

    glBindVertexArray(scrittaVAO);
    glBindBuffer(GL_ARRAY_BUFFER, scrittaVBO);

    glBufferData(GL_ARRAY_BUFFER, sizeof(scrittaVertices),
        scrittaVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float),
        (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    exitTexture = TextureFromFile("exit_chiaro.png", "resources/textures");

    float exitVertices[] = {
        -0.11f, -0.83f, 0.0f, 1.0f,
        -0.11f, -0.95f, 0.0f, 0.0f,
         0.11f, -0.95f, 1.0f, 0.0f,

        -0.11f, -0.83f, 0.0f, 1.0f,
         0.11f, -0.95f, 1.0f, 0.0f,
         0.11f, -0.83f, 1.0f, 1.0f
    };

    glGenVertexArrays(1, &exitVAO);
    glGenBuffers(1, &exitVBO);

    glBindVertexArray(exitVAO);
    glBindBuffer(GL_ARRAY_BUFFER, exitVBO);

    glBufferData(GL_ARRAY_BUFFER, sizeof(exitVertices),
        exitVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE,
        4 * sizeof(float),
        (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
    initStanza();
}

void checkExitButton(GLFWwindow* window)
{
    double mouseX, mouseY;
    int width, height;

    glfwGetCursorPos(window, &mouseX, &mouseY);
    glfwGetWindowSize(window, &width, &height);

    exitHover = (mouseX >= -0.7f && mouseX <= -0.4f && mouseY >= -0.9f && mouseY <= -0.7f);

    if (exitHover) {
        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
    }

    if (width == 0 || height == 0)
        return;

    float x = 2.0f * mouseX / width - 1.0f;
    float y = 1.0f - 2.0f * mouseY / height;

    if (x >= -0.11f && x <= 0.11f &&
        y >= -0.95f && y <= -0.83f)
    {
        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT)
            == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
    }
}

bool isLeverFinished()
{
    return leverFinished;
}

void checkLeverClick(GLFWwindow* window)
{
    double mouseX, mouseY;
    int width, height;

    glfwGetCursorPos(window, &mouseX, &mouseY);
    glfwGetWindowSize(window, &width, &height);

    if (width == 0 || height == 0)
        return;

    float x = 2.0f * mouseX / width - 1.0f;
    float y = 1.0f - 2.0f * mouseY / height;

    if (x >= -0.72f && x <= -0.44f &&
        y >= -0.46f && y <= 0.27f)
    {
        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT)
            == GLFW_PRESS &&
            !leverAnimating && !leverFinished)
        {
            leverAnimating = true;
            leverStartTime = glfwGetTime();
            if (engine)
            {
                engine->play2D("resources/media/lever.wav", false);
            }
        }
    }
}

void updateLever()
{
    if (leverAnimating)
    {
        float t = (float)(glfwGetTime() - leverStartTime);

        if (t >= 1.0f)
        {
            t = 1.0f;
            leverAnimating = false;
            leverFinished = true;
        }

        leverAngle = 60.0f * t;
    }
}

void drawMenuStart(int width, int height)
{
    updateLever();
    glEnable(GL_DEPTH_TEST);

    glClearColor(0.049f, 0.056f, 0.091f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    leverShader->use();

    glUniform3f(glGetUniformLocation(leverShader->ID, "lightPos"), 5.0f, 10.0f, 5.0f);

    glm::mat4 model = glm::mat4(1.0f);

    model = glm::translate(model, glm::vec3(-4.4f, 0.0f, 0.6f));

    model = glm::rotate(model, glm::radians(35.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(0.415f));
    model = glm::translate(model, glm::vec3(0.0f, 0.1f, 0.0f));


    glm::mat4 view = glm::lookAt(
        glm::vec3(0.0f, 3.2f, 12.0f),
        glm::vec3(0.0f, 1.4f, -1.0f),
        glm::vec3(0.0f, 1.0f, 0.0f)
    );

    glm::mat4 projection = glm::perspective(
        glm::radians(40.0f),
        (float)width / height,
        0.1f, 100.0f
    );

    leverShader->setMat4("model", model);
    leverShader->setMat4("view", view);
    leverShader->setMat4("projection", projection);

    glUniform3f(glGetUniformLocation(leverShader->ID, "objectColor"), 0.3f, 0.3f, 0.3f);
    base->Draw(*leverShader);

    glUniform3f(glGetUniformLocation(leverShader->ID, "objectColor"), 0.8f, 0.1f, 0.1f);

    glm::mat4 leverModel = model;

    glm::vec3 pivot(0.0f, 1.0f, 0.0f);

    leverModel = glm::translate(leverModel, pivot);

    leverModel = glm::rotate(
        leverModel,
        glm::radians(leverAngle),
        glm::vec3(1.0f, 0.0f, 0.0f)
    );

    leverModel = glm::translate(leverModel, -pivot);

    leverShader->setMat4("model", leverModel);

    leva->Draw(*leverShader);

    drawStanza(view, projection, glm::vec3(0.0f, 3.2f, 12.0f));

    glDisable(GL_DEPTH_TEST);

    menuShader->use();

    menuShader->setInt("hover", false);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glActiveTexture(GL_TEXTURE0);
    menuShader->setInt("menuTexture", 0);

    glBindTexture(GL_TEXTURE_2D, scrittaTexture);
    glBindVertexArray(scrittaVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    glBindVertexArray(0);

    glBindTexture(GL_TEXTURE_2D, exitTexture);
    glBindVertexArray(exitVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    menuShader->setInt("hover", exitHover);
    glBindTexture(GL_TEXTURE_2D, exitTexture);
    glBindVertexArray(exitVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    glDisable(GL_BLEND);
}