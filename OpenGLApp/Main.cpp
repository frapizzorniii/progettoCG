#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "shader_s.h"
#include "texture.h"
#include "stb_image.h"
#include "collisionsBlock.h"
#include "player.h"

#include "stb_image.h"

#include <iostream>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cstring>
#include <vector>
#include <algorithm>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);
void drawQuad(const Shader& shader, unsigned int VAO, unsigned int texture, float x, float y, float w, float h);

// settings
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

int fbWidth = SCR_WIDTH;
int fbHeight = SCR_HEIGHT;
float zoom = 2.0f;          

float deltaTime = 0.0f;
float lastFrame = 0.0f;

float animationTime = 0.0f;

int mapMode = 0;    // 0 = normal, 1 = map
int M_pressed = 0;  // to activate map mode

int main()
{
    // glfw: initialize and configure
    // ------------------------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    // glfw window creation
    // --------------------
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "ItTakes3", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // glad: load all OpenGL function pointers
    // ---------------------------------------
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    glViewport(0, 0, fbWidth, fbHeight);

    // build and compile our shader program
    // ------------------------------------
    Shader ourShader("shader.vs", "shader.fs");

    // set up vertex data (and buffer(s)) and configure vertex attributes 
    // ------------------------------------------------------------------
    float vertices[] = {
        // positions          // texture coords
         1.0f, 0.0f, 0.0f,    1.0f, 1.0f, // top right
         1.0f, 1.0f, 0.0f,    1.0f, 0.0f, // bottom right
         0.0f, 1.0f, 0.0f,    0.0f, 0.0f, // bottom left
         0.0f, 0.0f, 0.0f,    0.0f, 1.0f  // top left
    };
    unsigned int indices[] = {
        0, 1, 3, // first triangle
        1, 2, 3  // second triangle
    };
    unsigned int VBO, VAO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // texture coord attribute
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // load and create a TEXTURE 
    // -------------------------
    stbi_set_flip_vertically_on_load(true);
    int mapWidth, mapHeight;
    unsigned int textureMap = loadTexture("sfondo_itTakesThree.png", &mapWidth, &mapHeight);
    if (textureMap == 0)
    {
        glfwTerminate();
        return -1;
    }

    ourShader.use();
    ourShader.setInt("ourTexture", 0);

    // OSTACOLI
    std::vector<float> verticesBlock;
    std::vector<unsigned int> indicesBlock;

    for (int i = 0; i < numObstacles; i++)
    {
        float left = obstacles[i].x;
        float right = obstacles[i].x + obstacles[i].width;
        float top = obstacles[i].y;
        float bottom = obstacles[i].y + obstacles[i].height;

        verticesBlock.insert(verticesBlock.end(), {
            right, top, 0.0f,
            right, bottom, 0.0f,
            left, bottom, 0.0f,
            left, top, 0.0f
            });

        unsigned int k = i * 4;

        indicesBlock.insert(indicesBlock.end(),
            {
                k, k + 1, k + 3,
                k + 1, k + 2, k + 3
            });

    }

    // rettangoli per le collisioni
    unsigned int VAOBlock, VBOBlock, EBOBlock;

    glGenVertexArrays(1, &VAOBlock);
    glGenBuffers(1, &VBOBlock);
    glGenBuffers(1, &EBOBlock);

    glBindVertexArray(VAOBlock);

    glBindBuffer(GL_ARRAY_BUFFER, VBOBlock);
    glBufferData(GL_ARRAY_BUFFER, verticesBlock.size() * sizeof(float), verticesBlock.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBOBlock);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indicesBlock.size() * sizeof(unsigned int), indicesBlock.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);          //trasparenza del personaggio

    lastFrame = static_cast<float>(glfwGetTime());

    // render loop
    // -----------
    while (!glfwWindowShouldClose(window))
    {
        // UPDATE: input & camera
        // ----------------------
        // Delta time
        float currentFrame = static_cast<float>(glfwGetTime());

        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Input
        processInput(window);

        // BLOCCO PLAYER (per non muoversi fuori dallo sfondo)
        player.x = std::min(std::max(player.x, 0.0f), (float)mapWidth - player.width);
        player.y = std::min(std::max(player.y, 0.0f), (float)mapHeight - player.height);

        // centro del player = centro della visuale
        float camX = player.x + player.width / 2.0f;
        float camY = player.y + player.height / 2.0f;

        // meta' della porzione di mappa visibile (finestra / zoom)
        float halfW = (fbWidth / zoom) / 2.0f;
        float halfH = (fbHeight / zoom) / 2.0f;

		// BLOCCO CAMERA (visuale non fuori dallo sfondo)
        if (2.0f * halfW < mapWidth)
            camX = std::min(std::max(camX, halfW), (float)mapWidth - halfW);
        else
            camX = mapWidth / 2.0f;     // finestra piu' larga della mappa: la centro

        if (2.0f * halfH < mapHeight)
            camY = std::min(std::max(camY, halfH), (float)mapHeight - halfH);
        else
            camY = mapHeight / 2.0f;    // finestra piu' alta della mappa: la centro

        // WORLD (tutto ciò che sta sulla mappa)
        // -------------------------------------
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glm::mat4 projection = glm::ortho(camX - halfW, camX + halfW, camY + halfH, camY - halfH, -1.0f, 1.0f);

        ourShader.use();
        ourShader.setMat4("projection", projection);
        ourShader.setMat4("view", glm::mat4(1.0f)); 
        ourShader.setInt("isBlock", 0);

        // SFONDO
        drawQuad(ourShader, VAO, textureMap, 0.0f, 0.0f, (float)mapWidth, (float)mapHeight);

        // PLAYER: la texture giusta per stato/frame, presa dalla cache
        drawQuad(ourShader, VAO, getTexture(selectImage()), player.x, player.y, player.width, player.height);

        // HUD (ciò che resta fermo mentre la mappa scorre)
		// -------------------------------------------------
        glm::mat4 hudProjection = glm::ortho(0.0f, (float)fbWidth, (float)fbHeight, 0.0f, -1.0f, 1.0f);
        ourShader.setMat4("projection", hudProjection);

        // FRECCE MAPPA (mapMode)
        if (mapMode) {
            float S = 80.0f;    // lato della freccia 
            float m = 2.0f;     // distanza dal bordo della finestra

            drawQuad(ourShader, VAO, getTexture("resources/textures/arrows/arrow_up.png"), fbWidth / 2.0f - S / 2.0f, m, S, S);
            drawQuad(ourShader, VAO, getTexture("resources/textures/arrows/arrow_down.png"), fbWidth / 2.0f - S / 2.0f, fbHeight - m - S, S, S);
            drawQuad(ourShader, VAO, getTexture("resources/textures/arrows/arrow_left.png"),  m, fbHeight / 2.0f - S / 2.0f, S, S);
            drawQuad(ourShader, VAO, getTexture("resources/textures/arrows/arrow_right.png"), fbWidth - m - S, fbHeight / 2.0f - S / 2.0f, S, S);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // optional: de-allocate all resources once they've outlived their purpose:
    // ------------------------------------------------------------------------
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);

    glDeleteVertexArrays(1, &VAOBlock);
    glDeleteBuffers(1, &VBOBlock);
    glDeleteBuffers(1, &EBOBlock);

    glDeleteTextures(1, &textureMap);

    // glfw: terminate, clearing all previously allocated GLFW resources.
    // ------------------------------------------------------------------
    glfwTerminate();
    return 0;
}

// drawQuad disegna il il quad come rettangolo con la texture data
void drawQuad(const Shader& shader, unsigned int VAO, unsigned int texture, float x, float y, float w, float h)
{
    // model matrix che scala il quad a w x h e lo trasla in (x, y)
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(x, y, 0.0f));
    model = glm::scale(model, glm::vec3(w, h, 1.0f));
    shader.setMat4("model", model);

    // i vertici del quad sono colorati con la texture
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly
// ---------------------------------------------------------------------------------------------------------
void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    float velocity = player.speed * deltaTime;

	// TASTO M per cambiare modalità mappa
    int M_now = (glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS);

    if (M_now && !M_pressed)  
        mapMode = !mapMode;
    M_pressed = M_now;             

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
    {
        player.y -= velocity;
        player.state = WALK_UP;
    }
    else if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
    {
        player.y += velocity;
        player.state = WALK_DOWN;
    }
    else if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
    {
        player.x -= velocity;
        player.state = WALK_LEFT;
    }
    else if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
    {
        player.x += velocity;
        player.state = WALK_RIGHT;
    }
    else
    {
        player.state = IDLE;
    }

    if (player.state != IDLE)
    {
        player.lastDirection = player.state;
    }

    if (player.state != IDLE)
    {
        animationTime += deltaTime;

        if (animationTime >= 0.15f)
        {
            if (player.frame == 0)
                player.frame = 1;
            else
                player.frame = 0;

            animationTime = 0.0f;
        }
    }
    else
    {
        player.frame = 0;
        animationTime = 0.0f;
    }
}

// glfw: whenever the window size changed (by OS or user resize) this callback function executes
// ---------------------------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // finestra ridotta a icona: dimensioni 0
    if (width == 0 || height == 0)
        return;

    // aggiorna le globalin (finestra / zoom) 
    fbWidth = width;
    fbHeight = height;

    glViewport(0, 0, width, height);
}