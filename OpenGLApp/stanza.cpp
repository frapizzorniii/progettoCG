#include "stanza.h"
#include "model.h"
#include "shader_s.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <string>
#include <cmath>

// MODELLI DELLA STANZA 
static const std::string cartella = "resources/home";

static Model* tv;
static Model* lampada;
static Model* lava;
static Model* bolla;
static Model* vetro;

static Shader* stanzaShader;     // Phong con piu' luci (oggetti illuminati)
static Shader* sorgenteShader;   // sorgenti luminose (schermo e lava)

static unsigned int textureSchermo;
static unsigned int textureLegno;

// tavolo e muro: due rettangoli 
static unsigned int tavoloVAO, tavoloVBO;
static unsigned int muroVAO, muroVBO;

// POSIZIONI NELLA SCENA
static const glm::vec3 posizioneTV(0.1f, 0.0f, -1.0f);
static const float altezzaTV = 3.3f;
static const float rotazioneTV = 25.0f;           // gradi intorno all'asse verticale
static const glm::vec3 posizioneLampada(4.9f, 0.0f, -1.4f);
static const float altezzaLampada = 4.6f;

// COLORI DELLA STANZA
static const glm::vec3 coloreMuro(0.07f, 0.08f, 0.13f);
static const glm::vec3 luceAmbiente(0.16f, 0.15f, 0.20f);

// LUCI: 0 = lava, 1 = luce della stanza
static const glm::vec3 coloreLava = glm::vec3(1.0f, 0.45f, 0.28f) * 2.2f;
static const glm::vec3 posizioneLuceStanza(-7.0f, 9.0f, 7.0f);
static const glm::vec3 coloreLuceStanza = glm::vec3(0.85f, 0.78f, 0.70f) * 0.9f;

// ANIMAZIONE DELLA BOLLA
static const float altezzaSalitaBolla = 2.0f;

static glm::mat4 modelTV;
static glm::mat4 modelLampada;
static glm::vec3 baseLava;        // punto sull'asse della lampada, alla base della lava 
static glm::vec3 centroBolla;     // centro della bolla
static glm::vec3 luceLavaLocale;  // posizione della luce della lava

static void setVec3(Shader* shader, const std::string& nome, const glm::vec3& v)
{
    glUniform3f(glGetUniformLocation(shader->ID, nome.c_str()), v.x, v.y, v.z);
}

// bounding box di uno o piu' modelli 
static void aggiungiBoundingBox(Model* modello, glm::vec3& minimo, glm::vec3& massimo)
{
    for (unsigned int m = 0; m < modello->meshes.size(); m++)
        for (unsigned int v = 0; v < modello->meshes[m].vertices.size(); v++)
        {
            minimo = glm::min(minimo, modello->meshes[m].vertices[v].Position);
            massimo = glm::max(massimo, modello->meshes[m].vertices[v].Position);
        }
}

// model matrix per appoggiare un oggetto sul tavolo
static glm::mat4 appoggiaSulTavolo(glm::vec3 minimo, glm::vec3 massimo, glm::vec3 posizione, float altezza, float rotazione)
{
    float scala = altezza / (massimo.y - minimo.y);
    glm::vec3 centro = (minimo + massimo) * 0.5f;

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, posizione);
    model = glm::rotate(model, glm::radians(rotazione), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(scala));
    model = glm::translate(model, glm::vec3(-centro.x, -minimo.y, -centro.z));
    return model;
}

// crea un rettangolo (posizione, normale, coordinate texture per ogni vertice)
static void creaRettangolo(const float* vertici, unsigned int& VAO, unsigned int& VBO)
{
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, 6 * 8 * sizeof(float), vertici, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

void initStanza()
{
    stanzaShader = new Shader("stanza.vs", "stanza.fs");
    sorgenteShader = new Shader("stanza.vs", "sorgente.fs");

    // obj di Blender vanno letti senza ribaltare le immagini
    stbi_set_flip_vertically_on_load(false);
    tv = new Model(cartella + "/tv.obj");
    lampada = new Model(cartella + "/lampada.obj");
    lava = new Model(cartella + "/lava.obj");
    bolla = new Model(cartella + "/bolla.obj");
    vetro = new Model(cartella + "/vetro.obj");
    textureSchermo = TextureFromFile("schermo.png", cartella);
    textureLegno = TextureFromFile("Wood025_1K-JPG_Color.jpg", "resources/textures");
    stbi_set_flip_vertically_on_load(true);

    // POSIZIONI: ogni oggetto appoggiato sul tavolo
    glm::vec3 minimo(1e9f), massimo(-1e9f);
    aggiungiBoundingBox(tv, minimo, massimo);
    modelTV = appoggiaSulTavolo(minimo, massimo, posizioneTV, altezzaTV, rotazioneTV);

    glm::vec3 minimoL(1e9f), massimoL(-1e9f);
    aggiungiBoundingBox(lampada, minimoL, massimoL);
    aggiungiBoundingBox(lava, minimoL, massimoL);
    aggiungiBoundingBox(vetro, minimoL, massimoL);
    modelLampada = appoggiaSulTavolo(minimoL, massimoL, posizioneLampada, altezzaLampada, 0.0f);
    glm::vec3 centroL = (minimoL + massimoL) * 0.5f;
    luceLavaLocale = glm::vec3(centroL.x, centroL.y * 0.6f + minimoL.y * 0.4f, centroL.z);

    // perni per l'animazione
    glm::vec3 minimoLava(1e9f), massimoLava(-1e9f);
    aggiungiBoundingBox(lava, minimoLava, massimoLava);
    baseLava = glm::vec3(0.0f, minimoLava.y, 0.0f);
    glm::vec3 minimoBolla(1e9f), massimoBolla(-1e9f);
    aggiungiBoundingBox(bolla, minimoBolla, massimoBolla);
    centroBolla = (minimoBolla + massimoBolla) * 0.5f;

    // TAVOLO (legno)
    float tavolo[] = {
        // posizione            normale            texture
        -16.0f, 0.0f, -6.0f,    0.0f, 1.0f, 0.0f,   0.0f, 0.0f,
         16.0f, 0.0f,  6.0f,    0.0f, 1.0f, 0.0f,   6.0f, 2.5f,
         16.0f, 0.0f, -6.0f,    0.0f, 1.0f, 0.0f,   6.0f, 0.0f,
        -16.0f, 0.0f, -6.0f,    0.0f, 1.0f, 0.0f,   0.0f, 0.0f,
        -16.0f, 0.0f,  6.0f,    0.0f, 1.0f, 0.0f,   0.0f, 2.5f,
         16.0f, 0.0f,  6.0f,    0.0f, 1.0f, 0.0f,   6.0f, 2.5f,
    };
    creaRettangolo(tavolo, tavoloVAO, tavoloVBO);

    // MURO
    float muro[] = {
        -18.0f,  0.0f, -6.0f,   0.0f, 0.0f, 1.0f,   0.0f, 0.0f,
         18.0f,  0.0f, -6.0f,   0.0f, 0.0f, 1.0f,   1.0f, 0.0f,
         18.0f, 12.0f, -6.0f,   0.0f, 0.0f, 1.0f,   1.0f, 1.0f,
        -18.0f,  0.0f, -6.0f,   0.0f, 0.0f, 1.0f,   0.0f, 0.0f,
         18.0f, 12.0f, -6.0f,   0.0f, 0.0f, 1.0f,   1.0f, 1.0f,
        -18.0f, 12.0f, -6.0f,   0.0f, 0.0f, 1.0f,   0.0f, 1.0f,
    };
    creaRettangolo(muro, muroVAO, muroVBO);
}

// imposta il materiale per la mesh di un modello
static void impostaMateriale(const glm::vec3& diffuse, const glm::vec3& specular, float shininess)
{
    setVec3(stanzaShader, "material.diffuse", diffuse);
    setVec3(stanzaShader, "material.specular", specular);
    stanzaShader->setFloat("material.shininess", shininess);
}

// disegna un modello mesh per mesh: il colore viene dal file .mtl, lo schermo e la lava usano lo shader delle sorgenti luminose
static void disegnaModello(Model* modello, const glm::mat4& model)
{
    for (unsigned int i = 0; i < modello->meshes.size(); i++)
    {
        Mesh& mesh = modello->meshes[i];
        const std::string& nome = mesh.nomeMateriale;

        if (nome == "schermo")
        {
            sorgenteShader->use();
            sorgenteShader->setMat4("model", model);
            sorgenteShader->setInt("tipo", 1);
            sorgenteShader->setFloat("intensita", 1.15f);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, textureSchermo);
            sorgenteShader->setInt("texture_diffuse1", 0);
            mesh.Draw(*sorgenteShader);
            stanzaShader->use();
            continue;
        }

        stanzaShader->setMat4("model", model);
        stanzaShader->setBool("hasTexture", false);
        stanzaShader->setFloat("alpha", 1.0f);
        setVec3(stanzaShader, "emissive", glm::vec3(0.0f));

        glm::vec3 colore = glm::pow(mesh.coloreDiffuse, glm::vec3(1.0f / 2.2f));
        if (nome.empty() || nome == "DefaultMaterial")
            colore = glm::vec3(0.06f);

        impostaMateriale(colore, glm::vec3(0.35f), 48.0f);

        mesh.Draw(*stanzaShader);
    }
}

// disegna la lava (fondo o bolla) con lo shader delle sorgenti luminose
static void disegnaLava(Model* modello, const glm::mat4& model, const glm::vec3& viewPos)
{
    sorgenteShader->use();
    sorgenteShader->setMat4("model", model);
    sorgenteShader->setInt("tipo", 2);
    sorgenteShader->setFloat("intensita", 1.0f);
    setVec3(sorgenteShader, "viewPos", viewPos);
    modello->Draw(*sorgenteShader);
}

void drawStanza(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& viewPos)
{
    float tempo = (float)glfwGetTime();

    // ANIMAZIONE DELLA LAMPADA DI LAVA 
    // 1) la lava sul fondo si allunga e si allarga piano intorno alla sua base
    float allungamento = 0.5f + 0.5f * sin(tempo * 0.9f);
    float giro = glm::radians(6.0f * tempo);
    glm::mat4 modelLava = modelLampada;
    modelLava = glm::translate(modelLava, baseLava);
    modelLava = glm::rotate(modelLava, giro, glm::vec3(0.0f, 1.0f, 0.0f));
    modelLava = glm::scale(modelLava, glm::vec3(0.985f - 0.02f * allungamento, 1.0f + 0.06f * allungamento, 0.985f - 0.02f * allungamento));
    modelLava = glm::translate(modelLava, -baseLava);

    // 2) la bolla parte dalla testa della lava, si stacca, sale verso il centro del vetro e riscende
    float s = 0.5f - 0.5f * cos(tempo * 0.35f);
    float salita = altezzaSalitaBolla * s;
    glm::vec3 versoAsse = glm::vec3(-centroBolla.x, 0.0f, -centroBolla.z) * s;
    float deformazione = 0.06f * sin(tempo * 2.0f);
    glm::mat4 modelBolla = modelLampada;
    modelBolla = glm::rotate(modelBolla, giro, glm::vec3(0.0f, 1.0f, 0.0f));
    modelBolla = glm::translate(modelBolla, versoAsse + glm::vec3(0.0f, salita, 0.0f));
    modelBolla = glm::translate(modelBolla, centroBolla);
    modelBolla = glm::scale(modelBolla, glm::vec3(1.0f + deformazione, 1.0f - deformazione, 1.0f + deformazione));
    modelBolla = glm::translate(modelBolla, -centroBolla);


    // LUCI 
    glm::vec3 posizioneLava = glm::vec3(modelLampada * glm::vec4(luceLavaLocale, 1.0f));

    glm::vec3 posizioni[2] = { posizioneLava, posizioneLuceStanza };
    glm::vec3 colori[2] = { coloreLava, coloreLuceStanza };
    float lineare[2] = { 0.10f, 0.02f };
    float quadratico[2] = { 0.06f, 0.004f };

    sorgenteShader->use();
    sorgenteShader->setMat4("view", view);
    sorgenteShader->setMat4("projection", projection);

    stanzaShader->use();
    stanzaShader->setMat4("view", view);
    stanzaShader->setMat4("projection", projection);
    setVec3(stanzaShader, "viewPos", viewPos);
    setVec3(stanzaShader, "ambient", luceAmbiente);
    for (int i = 0; i < 2; i++)
    {
        std::string luce = "luci[" + std::to_string(i) + "]";
        setVec3(stanzaShader, luce + ".position", posizioni[i]);
        setVec3(stanzaShader, luce + ".color", colori[i]);
        stanzaShader->setFloat(luce + ".constant", 1.0f);
        stanzaShader->setFloat(luce + ".linear", lineare[i]);
        stanzaShader->setFloat(luce + ".quadratic", quadratico[i]);
    }

    // MURO E TAVOLO 
    stanzaShader->setMat4("model", glm::mat4(1.0f));
    stanzaShader->setFloat("alpha", 1.0f);
    setVec3(stanzaShader, "emissive", glm::vec3(0.0f));

    stanzaShader->setBool("hasTexture", false);
    impostaMateriale(coloreMuro, glm::vec3(0.05f), 24.0f);
    glBindVertexArray(muroVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    stanzaShader->setBool("hasTexture", true);
    impostaMateriale(glm::vec3(1.0f), glm::vec3(0.25f), 24.0f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureLegno);
    stanzaShader->setInt("texture_diffuse1", 0);
    glBindVertexArray(tavoloVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    // TV E LAMPADA 
    disegnaModello(tv, modelTV);
    disegnaModello(lampada, modelLampada);
    disegnaLava(lava, modelLava, viewPos);
    disegnaLava(bolla, modelBolla, viewPos);

    // VETRO DELLA LAMPADA (trasparente)
    stanzaShader->use();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    stanzaShader->setMat4("model", modelLampada);
    stanzaShader->setBool("hasTexture", false);
    stanzaShader->setFloat("alpha", 0.22f);
    setVec3(stanzaShader, "emissive", glm::vec3(0.05f, 0.03f, 0.03f));
    impostaMateriale(glm::vec3(0.55f, 0.68f, 0.80f), glm::vec3(1.0f), 128.0f);
    for (unsigned int i = 0; i < vetro->meshes.size(); i++)
        vetro->meshes[i].Draw(*stanzaShader);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}