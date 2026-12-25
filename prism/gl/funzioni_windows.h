#pragma once
// Su Windows opengl32 offre solo le funzioni di OpenGL 1.1: le altre si chiedono al driver dopo aver aperto la finestra.
#include <SDL.h>
#include <SDL_opengl.h>

#define FUNZIONI_GL(F) \
	F(PFNGLACTIVETEXTUREPROC, glActiveTexture) F(PFNGLATTACHSHADERPROC, glAttachShader) F(PFNGLBINDATTRIBLOCATIONPROC, glBindAttribLocation) \
	F(PFNGLBLENDEQUATIONPROC, glBlendEquation) F(PFNGLCOMPILESHADERPROC, glCompileShader) F(PFNGLCREATEPROGRAMPROC, glCreateProgram) \
	F(PFNGLCREATESHADERPROC, glCreateShader) F(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) \
	F(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog) F(PFNGLGETSHADERIVPROC, glGetShaderiv) F(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) \
	F(PFNGLLINKPROGRAMPROC, glLinkProgram) F(PFNGLSHADERSOURCEPROC, glShaderSource) F(PFNGLUNIFORM1IPROC, glUniform1i) \
	F(PFNGLUNIFORM1FPROC, glUniform1f) \
	F(PFNGLUNIFORM2FPROC, glUniform2f) \
	F(PFNGLUSEPROGRAMPROC, glUseProgram) F(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer)

#define DICHIARA_GL(tipo, nome) extern tipo caricata_##nome;
FUNZIONI_GL(DICHIARA_GL)
#undef DICHIARA_GL
#define glActiveTexture caricata_glActiveTexture
#define glAttachShader caricata_glAttachShader
#define glBindAttribLocation caricata_glBindAttribLocation
#define glBlendEquation caricata_glBlendEquation
#define glCompileShader caricata_glCompileShader
#define glCreateProgram caricata_glCreateProgram
#define glCreateShader caricata_glCreateShader
#define glEnableVertexAttribArray caricata_glEnableVertexAttribArray
#define glGetShaderInfoLog caricata_glGetShaderInfoLog
#define glGetShaderiv caricata_glGetShaderiv
#define glGetUniformLocation caricata_glGetUniformLocation
#define glLinkProgram caricata_glLinkProgram
#define glShaderSource caricata_glShaderSource
#define glUniform1i caricata_glUniform1i
#define glUniform1f caricata_glUniform1f
#define glUniform2f caricata_glUniform2f
#define glUseProgram caricata_glUseProgram
#define glVertexAttribPointer caricata_glVertexAttribPointer

bool caricaFunzioniGL(); // falso se il driver e' troppo vecchio
