#include "Lever.h"
#include <iostream>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

void loadLeverModel(const char* path)
{
    Assimp::Importer importer;

    const aiScene* scene = importer.ReadFile(
        path, aiProcess_Triangulate
    );

    if (scene == nullptr || !scene->HasMeshes())
    {
        std::cout << "Errore caricamento modello\n";
        return;
    }

    std::cout << "Modello caricato: " << path << std::endl;
}