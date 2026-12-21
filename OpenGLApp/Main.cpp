#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "shader_s.h"
#include "texture.h"
#include "stb_image.h"
#include "collisionsBlock.h"
#include "player.h"

#include "stb_image.h"

#include"menuStart.h"

#include <iostream>
#include <irrKlang.h>
#include "welcomePopup.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cstring>
#include <vector>
#include <algorithm>

struct Rect { float x, y, w, h; };
enum { ARROW_UP, ARROW_DOWN, ARROW_LEFT, ARROW_RIGHT };

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window, int width, int height); 
void drawQuad(const Shader& shader, unsigned int VAO, unsigned int texture, float x, float y, float w, float h);
bool pointInRect(float px, float py, const Rect& r);
Rectangle getPlayerFeetHitbox(float px, float py);

// settings
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;
int mapWidth = 0;
int mapHeight = 0;
int fbWidth = SCR_WIDTH;
int fbHeight = SCR_HEIGHT;
float zoom = 2.0f;          

float deltaTime = 0.0f;
float lastFrame = 0.0f;

bool menuStart = true;



float animationTime = 0.0f;
float soundCooldown = 0.0f;

int mapMode = false;    // 0 = normal, 1 = map
int M_pressed = false;  // to activate map mode

// Camera globale (per ricordare la posizione)
float camX = 0.0f;
float camY = 0.0f;
float mapCamSpeed = 300.0f;

// irrKlang
irrklang::ISoundEngine* engine = nullptr;


int main()
{   
    // irrKlang: initialize
    engine = irrklang::createIrrKlangDevice();
    if (!engine)
        return 0; // error starting up the engine
    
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
    unsigned int textureMap = loadTexture("resources/textures/sfondo_itTakesThree.png", &mapWidth, &mapHeight);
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

    // carichiamo le texture prima di mostrarlo per evitare blocchi
    getTexture("resources/textures/player/up_1.png");
    getTexture("resources/textures/player/up_2.png");
    getTexture("resources/textures/player/up_idle.png");

    getTexture("resources/textures/player/down_1.png");
    getTexture("resources/textures/player/down_2.png");
    getTexture("resources/textures/player/down_idle.png");

    getTexture("resources/textures/player/right_1.png");
    getTexture("resources/textures/player/right_2.png");
    getTexture("resources/textures/player/right_idle.png");

    getTexture("resources/textures/player/left_1.png");
    getTexture("resources/textures/player/left_2.png");
    getTexture("resources/textures/player/left_idle.png");

    getTexture("resources/textures/popup_bg.png");

    lastFrame = static_cast<float>(glfwGetTime());

    initMenuStart();

    if (!initPopup())
    {
        glfwTerminate();
        return -1;
    }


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

        if (menuStart)
        {
            checkExitButton(window);
            checkLeverClick(window);

            drawMenuStart(fbWidth, fbHeight);

            if (isLeverFinished()) {
                menuStart = false;
                openPopup({
                    "Benvenuto in ItTakes3!",
                    "Muoviti nella mappa e trova i minigiochi",
                    "Usa le freccette per muoverti",
                    "Premi M per esplorare meglio la mappa",
                    "[Premi X per chiudere]"
                    });
            }

        }
        else
        {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

            checkPopupClose(window);
            if (!isPopupOpen())
            {
                processInput(window, mapWidth, mapHeight);
            }

            // meta' della porzione di mappa visibile (finestra / zoom)
            float halfW = (fbWidth / zoom) / 2.0f;
            float halfH = (fbHeight / zoom) / 2.0f;

            // FRECCE
            float S = 80.0f;    // lato della freccia 
            float d = 2.0f;     // distanza dal bordo della finestra

            Rect arrows[4];
            arrows[ARROW_UP] = { fbWidth / 2.0f - S / 2.0f, d, S, S };
            arrows[ARROW_DOWN] = { fbWidth / 2.0f - S / 2.0f, fbHeight - d - S, S, S };
            arrows[ARROW_LEFT] = { d, fbHeight / 2.0f - S / 2.0f, S, S };
            arrows[ARROW_RIGHT] = { fbWidth - d - S, fbHeight / 2.0f - S / 2.0f, S, S };

            // CAMBIO IMMAGINE PLAYER
            const char* newImage = selectImage();

            // CAMERA
            if (!mapMode)
            {
                // modalita' normale: la camera segue il centro del player
                camX = player.x + player.width / 2.0f;
                camY = player.y + player.height / 2.0f;
            }
            else if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
            {
                // modalita' mappa: tasto sinistro tenuto premuto sopra una freccia
                double mx, my;
                glfwGetCursorPos(window, &mx, &my);

                // conversione coordinate da finestra a framebuffer (per lo zoom della finestra)
                int winW, winH;
                glfwGetWindowSize(window, &winW, &winH);
                if (winW > 0 && winH > 0)
                {
                    mx *= (double)fbWidth / winW;
                    my *= (double)fbHeight / winH;
                }

                float step = mapCamSpeed * deltaTime;

                if (pointInRect((float)mx, (float)my, arrows[ARROW_UP])) camY -= step;
                if (pointInRect((float)mx, (float)my, arrows[ARROW_DOWN])) camY += step;
                if (pointInRect((float)mx, (float)my, arrows[ARROW_LEFT])) camX -= step;
                if (pointInRect((float)mx, (float)my, arrows[ARROW_RIGHT])) camX += step;
            }

            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            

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

            /*
            // MOSTRARE BLOCCHI OSTACOLI
            ourShader.setInt("isBlock", 1);
            glBindVertexArray(VAOBlock);
            glDrawElements(GL_TRIANGLES, indicesBlock.size(), GL_UNSIGNED_INT, 0);
            */

            // HUD (ciò che resta fermo mentre la mappa scorre)
            // -------------------------------------------------
            glm::mat4 hudProjection = glm::ortho(0.0f, (float)fbWidth, (float)fbHeight, 0.0f, -1.0f, 1.0f);
            ourShader.setMat4("projection", hudProjection);

            // FRECCE MAPPA (mapMode)
            if (mapMode) {
                drawQuad(ourShader, VAO, getTexture("resources/textures/arrows/arrow_up.png"), arrows[ARROW_UP].x, arrows[ARROW_UP].y, arrows[ARROW_UP].w, arrows[ARROW_UP].h);
                drawQuad(ourShader, VAO, getTexture("resources/textures/arrows/arrow_down.png"), arrows[ARROW_DOWN].x, arrows[ARROW_DOWN].y, arrows[ARROW_DOWN].w, arrows[ARROW_DOWN].h);
                drawQuad(ourShader, VAO, getTexture("resources/textures/arrows/arrow_left.png"), arrows[ARROW_LEFT].x, arrows[ARROW_LEFT].y, arrows[ARROW_LEFT].w, arrows[ARROW_LEFT].h);
                drawQuad(ourShader, VAO, getTexture("resources/textures/arrows/arrow_right.png"), arrows[ARROW_RIGHT].x, arrows[ARROW_RIGHT].y, arrows[ARROW_RIGHT].w, arrows[ARROW_RIGHT].h);
            }

            if (isPopupOpen())
            {
                float boxW = 600.0f;
                float boxH = 280.0f;
                float boxX = (fbWidth - boxW) / 2.0f;
                float boxY = (fbHeight - boxH) / 2.0f;

                drawQuad(ourShader, VAO, getTexture("resources/textures/popup_bg.png"), boxX, boxY, boxW, boxH);
                drawPopup(fbWidth, fbHeight);
            }
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    engine->drop();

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

// pointInRect: true se il punto (px, py) sta dentro il rettangolo r
bool pointInRect(float px, float py, const Rect& r)
{
    return px >= r.x && px <= r.x + r.w && py >= r.y && py <= r.y + r.h;
}

Rectangle getPlayerFeetHitbox(float px, float py)
{
    Rectangle box;
    box.x = px + (player.width - player.collisionWidth) / 2.0f;
    box.y = py + (player.height - player.collisionHeight);
    box.width = player.collisionWidth;
    box.height = player.collisionHeight;
    return box;
}

// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly
// ---------------------------------------------------------------------------------------------------------
void processInput(GLFWwindow* window, int width, int height)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    float velocity = player.speed * deltaTime;
    float oldX = player.x;
    float oldY = player.y;
    float nextX = player.x;
    float nextY = player.y;

	// TASTO M per cambiare modalità mappa
    int M_now = (glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS);

    if (M_now && !M_pressed)  
        mapMode = !mapMode;
    M_pressed = M_now;

    if (soundCooldown > 0.0f)
        soundCooldown -= deltaTime;

    // il personaggio non si muove quando si esplora la mappa
    if (mapMode){
        player.state = IDLE;
        player.frame = 0;
        animationTime = 0.0f;
        return;
    }

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
    {
        nextY -= velocity;
        player.state = WALK_UP;
    }
    else if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
    {
        nextY += velocity;
        player.state = WALK_DOWN;
    }
    else if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
    {
        nextX -= velocity;
        player.state = WALK_LEFT;
    }
    else if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
    {
        nextX += velocity;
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

    Rectangle boxX = getPlayerFeetHitbox(nextX, player.y);
    if (!checkCollision(boxX))
    {
        player.x = nextX;
    }

    Rectangle boxY = getPlayerFeetHitbox(player.x, nextY);
    if (!checkCollision(boxY))
    {
        player.y = nextY;
    }

    // BLOCCO PLAYER (per non muoversi fuori dallo sfondo)
    player.x = std::min(std::max(player.x, 0.0f), (float)mapWidth - player.width);
    player.y = std::min(std::max(player.y, 0.0f), (float)mapHeight - player.height);

    bool isMoving = (player.x != oldX || player.y != oldY);
    if (player.state != IDLE)
    {   
        if (engine && soundCooldown <= 0.0f)
        {
            if (isMoving)
                engine->play2D("resources/media/footstep.wav", false);
            else
                engine->play2D("resources/media/collision.wav", false);

            soundCooldown = 0.30f;
        }

        animationTime += deltaTime;

        if (animationTime >= 0.15f)
        {
            if (player.frame == 0)
                player.frame = 1;
            else if (player.frame == 1)
                player.frame = 2;
            else if (player.frame == 2)
                player.frame = 3;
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