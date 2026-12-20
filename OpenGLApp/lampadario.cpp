#include "lampadario.h"
#include "model.h"
#include "shader_s.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <string>

// PARTI DEL LAMPADARIO
// ogni parte e' un file .obj separato in resources/lampadario/,
// cosi' ogni pianeta potra' avere la sua model matrix (animazione)
enum ParteLampadario {
    STRUTTURA, SOLE, MERCURIO, VENERE, TERRA, MARTE, GIOVE, SATURNO, URANO, NETTUNO,
    NUM_PARTI
};

static const char* nomiParti[NUM_PARTI] = {
    "struttura", "sole", "mercurio", "venere", "terra",
    "marte", "giove", "saturno", "urano", "nettuno"
};

// static: queste variabili sono visibili solo in questo file
// (evita conflitti di nomi con le variabili globali degli altri file)
static Model* parti[NUM_PARTI];
static Shader* lampadarioShader;

// POSIZIONE NEL MENU (coordinate del mondo della scena di Fra)
static glm::vec3 posizioneLampadario(7.5f, 6.0f, 0.0f);
static float scalaLampadario = 2.0f;            // da aumentare (provare 3.0f)
static float inclinazioneLampadario = 10.0f;    // gradi, asse X: lo vediamo un po' dall'alto
static float rotazioneLampadario = 220.0f;      // gradi, asse Y: bracci in diagonale (a X) 180+40

// colore della struttura (bracci, fili, ganci): non ha texture
static glm::vec3 coloreStruttura(0.85f, 0.75f, 0.55f);

void initLampadario()
{
    lampadarioShader = new Shader("lampadario.vs", "lampadario.fs");

    for (int i = 0; i < NUM_PARTI; i++)
    {
        std::string path = std::string("resources/lampadario/") + nomiParti[i] + ".obj";
        parti[i] = new Model(path);
    }
}

void drawLampadario(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& viewPos)
{
    lampadarioShader->use();
    lampadarioShader->setMat4("view", view);
    lampadarioShader->setMat4("projection", projection);

    // model matrix di tutto il lampadario: prima scala, poi trasla nella scena
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, posizioneLampadario);
    model = glm::rotate(model, glm::radians(inclinazioneLampadario), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotazioneLampadario), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(scalaLampadario));
    lampadarioShader->setMat4("model", model);

    for (int i = 0; i < NUM_PARTI; i++)
    {
        // la struttura non ha texture: usa un colore fisso
        bool conTexture = (i != STRUTTURA);
        lampadarioShader->setBool("hasTexture", conTexture);
        glUniform3f(glGetUniformLocation(lampadarioShader->ID, "colore"),
            coloreStruttura.x, coloreStruttura.y, coloreStruttura.z);

        parti[i]->Draw(*lampadarioShader);
    }
}
