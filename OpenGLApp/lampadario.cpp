#include "lampadario.h"
#include "model.h"
#include "shader_s.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <string>

// PARTI DEL LAMPADARIO (.obj)
enum ParteLampadario {
    STRUTTURA, SOLE, MERCURIO, VENERE, TERRA, MARTE, GIOVE, SATURNO, URANO, NETTUNO,
    NUM_PARTI
};

static const char* nomiParti[NUM_PARTI] = {
    "struttura", "sole", "mercurio", "venere", "terra",
    "marte", "giove", "saturno", "urano", "nettuno"
};

// MATERIALI (per i pianeti ambient e diffuse sono bianchi: il colore lo da' la texture)
struct Materiale {
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
    float shininess;
};

static const Materiale materiali[NUM_PARTI] = {
    // STRUTTURA: metallo verniciato color avorio, come nell'immagine di riferimento
    { glm::vec3(0.30f, 0.28f, 0.25f), glm::vec3(0.90f, 0.85f, 0.75f), glm::vec3(0.5f), 32.0f },
    // SOLE: non usa Phong (shader sole.fs)
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.0f), 1.0f },
    // MERCURIO, VENERE: riflesso debole
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.2f), 16.0f },
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.2f), 16.0f },
    // TERRA: oceani, riflesso piu' marcato e concentrato
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.5f), 64.0f },
    // MARTE
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.2f), 16.0f },
    // GIOVE, SATURNO, URANO, NETTUNO: riflesso morbido
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.3f), 24.0f },
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.3f), 24.0f },
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.3f), 24.0f },
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.3f), 24.0f },
};

static Model* parti[NUM_PARTI];
static Shader* lampadarioShader;   // Phong (pianeti e struttura)
static Shader* soleShader;         // sorgente luminosa (sole)

// POSIZIONE NEL MENU 
static glm::vec3 posizioneLampadario(7.5f, 6.0f, 0.0f);
static float scalaLampadario = 2.0f;
static float inclinazioneLampadario = 10.0f;    // gradi, asse X
static float rotazioneLampadario = 220.0f;      // gradi, asse Y

// LUCI
static const glm::vec3 centroSole(0.0f, -1.039f, 0.0f);
static const glm::vec3 coloreSole(1.0f, 0.82f, 0.55f);     // luce calda
// luce della stanza: arriva da davanti, in alto a sinistra
static const glm::vec3 direzioneStanza(0.4f, -0.5f, -1.0f);
static const glm::vec3 coloreStanza(0.70f, 0.65f, 0.62f);

static void setVec3(Shader* shader, const char* nome, const glm::vec3& v)
{
    glUniform3f(glGetUniformLocation(shader->ID, nome), v.x, v.y, v.z);
}

void initLampadario()
{
    lampadarioShader = new Shader("lampadario.vs", "lampadario.fs");
    soleShader = new Shader("lampadario.vs", "sole.fs");

    for (int i = 0; i < NUM_PARTI; i++)
    {
        std::string path = std::string("resources/lampadario/") + nomiParti[i] + ".obj";
        parti[i] = new Model(path);
    }
}

// imposta il materiale di una parte e la disegna con lo shader Phong
static void disegnaParte(int i)
{
    const Materiale& m = materiali[i];
    setVec3(lampadarioShader, "material.ambient", m.ambient);
    setVec3(lampadarioShader, "material.diffuse", m.diffuse);
    setVec3(lampadarioShader, "material.specular", m.specular);
    lampadarioShader->setFloat("material.shininess", m.shininess);

    // la struttura non ha texture: il colore viene solo dal materiale
    lampadarioShader->setBool("hasTexture", i != STRUTTURA);

    parti[i]->Draw(*lampadarioShader);
}

void drawLampadario(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& viewPos)
{
    // MODEL MATRIX di tutto il lampadario
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, posizioneLampadario);
    model = glm::rotate(model, glm::radians(inclinazioneLampadario), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotazioneLampadario), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(scalaLampadario));

    // posizione della luce nel mondo
    glm::vec3 posizioneLuce = glm::vec3(model * glm::vec4(centroSole, 1.0f));

    // 1) SOLE: sorgente luminosa, shader non illuminato 
    soleShader->use();
    soleShader->setMat4("view", view);
    soleShader->setMat4("projection", projection);
    soleShader->setMat4("model", model);
    setVec3(soleShader, "viewPos", viewPos);
    setVec3(soleShader, "coloreLuce", coloreSole);
    soleShader->setFloat("intensita", 1.25f);
    parti[SOLE]->Draw(*soleShader);

    // 2) PIANETI E STRUTTURA: Phong 
    lampadarioShader->use();
    lampadarioShader->setMat4("view", view);
    lampadarioShader->setMat4("projection", projection);
    lampadarioShader->setMat4("model", model);
    setVec3(lampadarioShader, "viewPos", viewPos);

    // luce del sole 
    setVec3(lampadarioShader, "light.position", posizioneLuce);
    setVec3(lampadarioShader, "light.ambient", coloreSole * 0.20f);
    setVec3(lampadarioShader, "light.diffuse", coloreSole * 1.5f);
    setVec3(lampadarioShader, "light.specular", coloreSole);
    // attenuazione 
    lampadarioShader->setFloat("light.constant", 1.0f);
    lampadarioShader->setFloat("light.linear", 0.045f);
    lampadarioShader->setFloat("light.quadratic", 0.0075f);

    // luce della stanza
    setVec3(lampadarioShader, "fillLight.direction", direzioneStanza);
    setVec3(lampadarioShader, "fillLight.diffuse", coloreStanza);
    setVec3(lampadarioShader, "fillLight.specular", coloreStanza * 0.6f);

    // l'anello di Saturno ha parti semitrasparenti
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (int i = 0; i < NUM_PARTI; i++)
    {
        if (i == SOLE || i == SATURNO)
            continue;
        disegnaParte(i);
    }
    disegnaParte(SATURNO);

    glDisable(GL_BLEND);
}
