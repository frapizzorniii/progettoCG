#pragma once

#include <glm/glm.hpp>

// Stanza del menu iniziale

// carica modelli, texture e shader 
void initStanza();
// disegna la stanza nella scena 3D del menu
void drawStanza(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& viewPos);
