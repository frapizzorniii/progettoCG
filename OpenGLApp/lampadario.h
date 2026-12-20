#pragma once

#include <glm/glm.hpp>

// Lampadario con i pianeti (sfondo animato del menu iniziale)
// initLampadario: carica i modelli e gli shader (una sola volta, prima del render loop)
// drawLampadario: disegna il lampadario nella scena 3D del menu, con la camera del menu
void initLampadario();
void drawLampadario(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& viewPos);
