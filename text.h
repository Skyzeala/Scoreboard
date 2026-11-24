#ifndef _SBTEXTMANAGER_
#define _SBTEXTMANAGER_

#include <vector>
#include <iostream>


#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/freeglut.h>
#endif


void initFont(GLuint &fontTex, const char* path, float pixelHeight);
void drawStringU(float x, float y, int windowWidth, int windowHeight, const char* str, const GLuint &fontTex); //draw a string using a ttf font


#endif