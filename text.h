#ifndef _SBTEXTMANAGER_
#define _SBTEXTMANAGER_

#include <vector>
#include <iostream>

#include "utilities.h"


#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/freeglut.h>
#endif


void initFont(GLuint &fontTex, const char* path, float pixelHeight);
void drawStringU(float x, float y, int windowWidth, int windowHeight, const char* str, const GLuint &fontTex); //draw a string using a ttf font




class Text {
public:
    static void draw(const std::string& fontPath, int px, float x, float y,
                     const std::string& utf8, int winW, int winH, Color c = {1, 1, 1});

private:
    //static FontFace* face(const std::string& path, int px);

};


#endif