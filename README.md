# Flex Compositor

on SA8295

**1. Architecture**
Receiving an H.264 stream from 192.168.1.5:50000.

![Architecture](doc/Architecture.png)

**2. extern function**

Add OpenGL rendering function

```
typedef struct {
    GLuint textureID;
    unsigned int width;
    unsigned int height;
} AUOTexture;

extern "C" void auo_draw(AUOTexture auoTexture, unsigned int viewWidth, unsigned int viewHeight)

```