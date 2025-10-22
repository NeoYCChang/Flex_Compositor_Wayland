// auo_drawlib.h
#ifndef AUO_DRAWLIB_H
#define AUO_DRAWLIB_H

#ifdef __cplusplus
extern "C" {
#endif

#include <GLES2/gl2.h>

typedef struct {
    GLuint textureID;
    unsigned int width;
    unsigned int height;
} AUOTexture;

typedef void (*AUO_Draw)(AUOTexture auoTexture, unsigned int viewWidth, unsigned int viewHeight);

#ifdef __cplusplus
}
#endif

#endif // AUO_DRAWLIB_H
