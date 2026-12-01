#ifndef TEXTURE_H
#define TEXTURE_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include "stb_image.h"

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>

// loadTexture: carica un'immagine da file e crea una texture OpenGL
unsigned int loadTexture(const char* path, int* outWidth = nullptr, int* outHeight = nullptr){
	stbi_set_flip_vertically_on_load(true);
	int width, height, nrChannels;

	unsigned char* data = stbi_load(path, &width, &height, &nrChannels, 4);

    if (data == NULL)
    {
        std::cout << "Failed to load texture" << std::endl;
        return 0;
    }

    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    // parametri texture
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // creazione texture
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    stbi_image_free(data);
    if (outWidth)  *outWidth = width;
    if (outHeight) *outHeight = height;
    return texture;
}

// Cache delle texture per evitare di ricaricare la stessa immagine più volte
std::map<std::string, unsigned int>& textureCache()
{
    static std::map<std::string, unsigned int> cache;
    return cache;
}

// getTexture: restituisce l'ID della texture per il percorso specificato, caricandola se necessario
unsigned int getTexture(const std::string& path)
{
    std::map<std::string, unsigned int>& cache = textureCache();

    auto it = cache.find(path);
    if (it != cache.end())
        return it->second; // gia' caricata

    unsigned int id = loadTexture(path.c_str());
    cache[path] = id; // un file mancante non viene riprovato a ogni frame
    return id;
}

#endif