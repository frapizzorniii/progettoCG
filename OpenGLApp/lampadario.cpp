#include "lampadario.h"
#include "model.h"
#include "shader_s.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <string>
#include <cmath>

// PARTI DEL LAMPADARIO
enum ParteLampadario {
    STRUTTURA, SOLE, MERCURIO, VENERE, TERRA, MARTE, GIOVE, SATURNO, URANO, NETTUNO,
    NUM_PARTI
};

static const char* nomiParti[NUM_PARTI] = {
    "struttura", "sole", "mercurio", "venere", "terra",
    "marte", "giove", "saturno", "urano", "nettuno"
};

// MATERIALI
struct Materiale {
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
    float shininess;
};

static const Materiale materiali[NUM_PARTI] = {
    // STRUTTURA: metallo verniciato color avorio, come nell'immagine di riferimento
    { glm::vec3(0.30f, 0.28f, 0.25f), glm::vec3(0.90f, 0.85f, 0.75f), glm::vec3(0.5f), 32.0f },
    // SOLE: non usa Phong (shader sole.fs), valori non usati
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.0f), 1.0f },
    // MERCURIO, VENERE: rocciosi, riflesso debole
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.2f), 16.0f },
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.2f), 16.0f },
    // TERRA: oceani, riflesso piu' marcato e concentrato
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.5f), 64.0f },
    // MARTE
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.2f), 16.0f },
    // GIOVE, SATURNO, URANO, NETTUNO: giganti gassosi, riflesso morbido
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.3f), 24.0f },
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.3f), 24.0f },
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.3f), 24.0f },
    { glm::vec3(1.0f), glm::vec3(1.0f), glm::vec3(0.3f), 24.0f },
};

// ANIMAZIONE: rotazione di ogni parte sul proprio asse (gradi al secondo)
static const float velocitaRotazione[NUM_PARTI] = {
    0.0f,     // STRUTTURA 
    6.0f,     // SOLE
    25.0f,    // MERCURIO
    -15.0f,   // VENERE 
    40.0f,    // TERRA
    38.0f,    // MARTE
    70.0f,    // GIOVE 
    60.0f,    // SATURNO
    30.0f,    // URANO
    45.0f     // NETTUNO
};

// static: queste variabili sono visibili solo in questo file
static Model* parti[NUM_PARTI];
static glm::vec3 centriParti[NUM_PARTI];   // centro di ogni parte 
static Shader* lampadarioShader;   // Phong (pianeti e struttura)
static Shader* soleShader;         // sorgente luminosa (sole)

// POSIZIONE NEL MENU (coordinate del mondo della scena di Fra)
static glm::vec3 posizioneLampadario(7.5f, 6.0f, 0.0f);
static float scalaLampadario = 2.0f;
static float inclinazioneLampadario = 10.0f;    // gradi, asse X: lo vediamo un po' dall'alto
static float rotazioneLampadario = 220.0f;      // gradi, asse Y: posizione iniziale (Giove e Saturno davanti)

// ANIMAZIONE DI TUTTO IL LAMPADARIO
static float velocitaLampadario = 8.0f;         // gradi al secondo intorno al suo asse 
static float ampiezzaOscillazione = 1.5f;       // gradi: leggero dondolio, come un oggetto appeso
static const glm::vec3 puntoAggancio(0.0f, 0.5f, 0.0f);

// SATURNO: gira intorno all'asse perpendicolare all'anello
static const glm::vec3 asseSaturno(0.0f, 0.9397f, 0.342f);   // normale dell'anello 
static float orientamentoSaturno = 90.0f;                     // gradi: gira l'anello verso la camera

// LUCI
static const glm::vec3 centroSole(0.0f, -1.039f, 0.0f);
static const glm::vec3 coloreSole(1.0f, 0.82f, 0.55f);     // luce calda
// luce della stanza: arriva da davanti, in alto a sinistra, piu' debole del sole
static const glm::vec3 direzioneStanza(0.4f, -0.5f, -1.0f);
static const glm::vec3 coloreStanza(0.70f, 0.65f, 0.62f);

static void setVec3(Shader* shader, const char* nome, const glm::vec3& v)
{
    glUniform3f(glGetUniformLocation(shader->ID, nome), v.x, v.y, v.z);
}

// centro di un modello: media dei vertici di tutte le sue mesh
static glm::vec3 calcolaCentro(Model* modello)
{
    glm::vec3 somma(0.0f);
    int numVertici = 0;
    for (unsigned int m = 0; m < modello->meshes.size(); m++)
    {
        for (unsigned int v = 0; v < modello->meshes[m].vertices.size(); v++)
        {
            somma += modello->meshes[m].vertices[v].Position;
            numVertici++;
        }
    }
    return (numVertici > 0) ? somma / (float)numVertici : glm::vec3(0.0f);
}

void initLampadario()
{
    lampadarioShader = new Shader("lampadario.vs", "lampadario.fs");
    soleShader = new Shader("lampadario.vs", "sole.fs");

    for (int i = 0; i < NUM_PARTI; i++)
    {
        std::string path = std::string("resources/lampadario/") + nomiParti[i] + ".obj";
        parti[i] = new Model(path);
        centriParti[i] = calcolaCentro(parti[i]);
    }
    // per Saturno il perno e' il centro del pianeta (l'anello e' centrato su di lui)
}

// model matrix di una parte
static glm::mat4 modelParte(int i, const glm::mat4& modelLampadario, float tempo)
{
    if (i == STRUTTURA)
        return modelLampadario;

    float angolo = velocitaRotazione[i] * tempo;
    glm::vec3 perno = centriParti[i];

    glm::mat4 model = modelLampadario;
    model = glm::translate(model, perno);
    if (i == SATURNO)
    {
        // prima orienta l'anello verso la camera, poi gira intorno all'asse dell'anello
        model = glm::rotate(model, glm::radians(orientamentoSaturno), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::rotate(model, glm::radians(angolo), asseSaturno);
    }
    else
    {
        model = glm::rotate(model, glm::radians(angolo), glm::vec3(0.0f, 1.0f, 0.0f));
    }
    model = glm::translate(model, -perno);
    return model;
}

// imposta il materiale di una parte e la disegna con lo shader Phong
static void disegnaParte(int i, const glm::mat4& modelLampadario, float tempo)
{
    lampadarioShader->setMat4("model", modelParte(i, modelLampadario, tempo));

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
    float tempo = (float)glfwGetTime();

    // MODEL MATRIX di tutto il lampadario
    float rotazione = rotazioneLampadario + velocitaLampadario * tempo;
    float dondolioX = ampiezzaOscillazione * sin(tempo * 0.8f);
    float dondolioZ = ampiezzaOscillazione * 0.7f * sin(tempo * 0.6f + 1.0f);

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, posizioneLampadario);
    model = glm::scale(model, glm::vec3(scalaLampadario));
    model = glm::rotate(model, glm::radians(inclinazioneLampadario), glm::vec3(1.0f, 0.0f, 0.0f));
    // dondolio: rotazione intorno al punto di aggancio (trasla, ruota, trasla indietro)
    model = glm::translate(model, puntoAggancio);
    model = glm::rotate(model, glm::radians(dondolioX), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(dondolioZ), glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::translate(model, -puntoAggancio);
    model = glm::rotate(model, glm::radians(rotazione), glm::vec3(0.0f, 1.0f, 0.0f));

    // posizione della luce nel mondo: il centro del sole trasformato dalla model matrix
    glm::vec3 posizioneLuce = glm::vec3(model * glm::vec4(centroSole, 1.0f));

    // 1) SOLE: sorgente luminosa, shader non illuminato 
    soleShader->use();
    soleShader->setMat4("view", view);
    soleShader->setMat4("projection", projection);
    soleShader->setMat4("model", modelParte(SOLE, model, tempo));
    setVec3(soleShader, "viewPos", viewPos);
    setVec3(soleShader, "coloreLuce", coloreSole);
    soleShader->setFloat("intensita", 1.25f);
    parti[SOLE]->Draw(*soleShader);

    // 2) PIANETI E STRUTTURA: Phong 
    lampadarioShader->use();
    lampadarioShader->setMat4("view", view);
    lampadarioShader->setMat4("projection", projection);
    setVec3(lampadarioShader, "viewPos", viewPos);

    // luce del sole (slide 9.1: ambient basso, diffuse = colore della luce, specular pieno)
    setVec3(lampadarioShader, "light.position", posizioneLuce);
    setVec3(lampadarioShader, "light.ambient", coloreSole * 0.20f);
    setVec3(lampadarioShader, "light.diffuse", coloreSole * 1.5f);
    setVec3(lampadarioShader, "light.specular", coloreSole);
    // attenuazione (valori della tabella di Light casters per una distanza di circa 100)
    lampadarioShader->setFloat("light.constant", 1.0f);
    lampadarioShader->setFloat("light.linear", 0.045f);
    lampadarioShader->setFloat("light.quadratic", 0.0075f);

    // luce della stanza
    setVec3(lampadarioShader, "fillLight.direction", direzioneStanza);
    setVec3(lampadarioShader, "fillLight.diffuse", coloreStanza);
    setVec3(lampadarioShader, "fillLight.specular", coloreStanza * 0.6f);

    // l'anello di Saturno ha parti semitrasparenti: serve il blending
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (int i = 0; i < NUM_PARTI; i++)
    {
        if (i == SOLE || i == SATURNO)
            continue;
        disegnaParte(i, model, tempo);
    }
    disegnaParte(SATURNO, model, tempo);

    glDisable(GL_BLEND);
}
