#include "eglcompositortexture_nv12.h"

EGLCompositorTexture_NV12::EGLCompositorTexture_NV12(iSource* source, QOpenGLContext *share, QObject *parent)
    : QObject(parent), m_source(source)
{
    init(m_source, share);
}

EGLCompositorTexture_NV12::~EGLCompositorTexture_NV12()
{
    QMetaObject::invokeMethod(this, "destroy_context", Qt::QueuedConnection);
    if(m_thread){
        m_thread->requestInterruption();
        m_thread->quit();         // Asks event loop to exit (if you use one)
        m_thread->wait();         // Blocks until thread exits
    }
    delete m_thread;
}

GLuint EGLCompositorTexture_NV12::getTextureID()
{
    if(m_fbo){
        return m_fbo->texture();
    }
    else{
        return 0;
    }
}

void EGLCompositorTexture_NV12::render_async()
{
    if(m_isInit){
        QMetaObject::invokeMethod(this, "render", Qt::QueuedConnection);
    }
}

void EGLCompositorTexture_NV12::render()
{
    // QElapsedTimer timer;
    // timer.start(); 
    if (!m_context->makeCurrent(m_source->getSurface()))
        return;
    QOpenGLFunctions *f = m_context->functions();
    f->glViewport(0, 0, m_source->getSize().width(), m_source->getSize().height());
    f->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    f->glClearColor(.4f, .7f, .1f, 0.5f);

    GLenum currentTarget = GL_TEXTURE_2D;
    f->glEnable(GL_BLEND);
    f->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    bindFBO();
    m_program->bind();
    m_vao->bind();
    QList<GLuint> textureids = m_source->getTextures();
    m_program->bind();
    if(textureids.size() == 2){
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureids[0]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, textureids[1]);
        f->glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
    m_program->release();
    m_vao->release();
    releaseFBO();
    f->glFinish();
    emit render_finish();
    // qDebug() << "enqueueImage elapsed:" << timer.nsecsElapsed() / 1e6 << "ms";  // 顯示毫秒（浮點數）
}

void EGLCompositorTexture_NV12::init(iSource* source, QOpenGLContext *share)
{
    m_context = new QOpenGLContext();
    m_context->setShareContext(share);
    m_context->setFormat(source->getFormat());
    m_context->create();

    m_thread = new QThread();
    m_context->moveToThread(m_thread);
    this->moveToThread(m_thread);
    connect(m_thread, &QThread::started, this, [=]() {
        if (!m_context->makeCurrent(source->getSurface()))
            return;
        QOpenGLFunctions *f = m_context->functions();
        f->glClearColor(0.0f, 0.1f, 0.25f, 1.0f);
        f->glViewport(0, 0, source->getSize().width(), source->getSize().height());
        static const char *vertexShaderSource =
            "attribute vec4 a_position;\n"
            "attribute vec2 a_texcoord;\n"
            "varying vec2 v_texcoord;\n"
            "void main()\n"
            "{\n"
            "    v_texcoord = a_texcoord;\n"
            "    gl_Position = a_position;\n"
            "}\n";

        static const char *fragmentShaderSource =
            "uniform sampler2D textureY;\n"
            "uniform sampler2D textureUV;\n"
            "varying vec2 v_texcoord;\n"
            "void main() {\n"
                "vec3 yuv;\n"
                "vec3 rgb;\n"
                "yuv.x = texture2D(textureY, v_texcoord).r - 0.0625;\n"
                "yuv.y = texture2D(textureUV, v_texcoord).r - 0.5;\n"
                "yuv.z = texture2D(textureUV, v_texcoord).g - 0.5;\n"
                "rgb = mat3(1, 1, 1,\n"
                "        0, -0.39465, 2.03211,\n"
                "        1.13983, -0.58060, 0) * yuv;\n"
                "gl_FragColor = vec4(rgb,1);\n"
            "}\n";
        m_program = new QOpenGLShaderProgram;
        m_program->addCacheableShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource);
        m_program->addCacheableShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource);
        // Link shader pipeline
        if (!m_program->link())
            return;

        // Bind shader pipeline for use
        if (!m_program->bind())
            return;
        m_program->setUniformValue("textureY", 0);
        m_program->setUniformValue("textureUV", 1);
        m_program->release();
        setNormalMode(m_program, m_vbo, m_vao);
        createFBO(source);
        m_isInit = true;
        render_init();
    });

    m_thread->start();
}

void EGLCompositorTexture_NV12::render_init()
{
    if (!m_context->makeCurrent(m_source->getSurface()))
        return;

    QOpenGLFunctions *f = m_context->functions();
    f->glViewport(0, 0, m_source->getSize().width(), m_source->getSize().height());
    f->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    f->glClearColor(.4f, .7f, .1f, 0.5f);

    GLenum currentTarget = GL_TEXTURE_2D;
    f->glEnable(GL_BLEND);
    f->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    bindFBO();
    m_program->bind();
    m_vao->bind();
    QList<GLuint> textureids = m_source->getTextures();
    m_program->bind();
    for (GLuint textureid : textureids) {
        glBindTexture(GL_TEXTURE_2D, textureid);
        f->glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
    m_program->release();
    m_vao->release();
    releaseFBO();
}

void EGLCompositorTexture_NV12::setNormalMode(QOpenGLShaderProgram*& program, QOpenGLBuffer*& vbo, QOpenGLVertexArrayObject*& vao)
{
    createVBO(vbo);
    createVAO(program, vbo ,vao);
}

void EGLCompositorTexture_NV12::createVBO(QOpenGLBuffer*& vbo)
{
    if(vbo)
    {
        vbo->destroy();
        delete vbo;
    }
    QVector<QVector3D> vertices = QVector<QVector3D>(4);
    QVector<QVector2D> texcoord = QVector<QVector2D>(4);
    vertices[0] = QVector3D(-1.0f, 1.0f, 0.0f);vertices[1] = QVector3D(-1.0f, -1.0f, 0.0f);
    vertices[2] = QVector3D(1.0f, 1.0f, 0.0f);vertices[3] = QVector3D(1.0f, -1.0f, 0.0f);

    texcoord[0] = QVector2D(0.0f, 0.0f);texcoord[1] = QVector2D(0.0f, 1.0f);
    texcoord[2] = QVector2D(1.0f, 0.0f);texcoord[3] = QVector2D(1.0f, 1.0f);

    vbo = new QOpenGLBuffer;
    vbo->create();
    vbo->bind();
    vbo->allocate(vertices.data(),sizeof(QVector3D)*4 + sizeof(QVector2D)*4);
    vbo->write(sizeof(QVector3D)*4, texcoord.data(), sizeof(QVector2D)*4);

    vbo->release();
}

void EGLCompositorTexture_NV12::createVAO(QOpenGLShaderProgram*& program, QOpenGLBuffer*& vbo, QOpenGLVertexArrayObject*& vao)
{
    if(!program || !vbo)
        return;
    if(vao != nullptr)
    {
        vao->destroy();
        delete vao;
    }
    vbo->bind();
    vao = new QOpenGLVertexArrayObject;
    vao->create();
    vao->bind();
    program->bind();

    int offset = 0;

    // Tell OpenGL programmable pipeline how to locate vertex position data
    int vertexLocation = program->attributeLocation("a_position");
    program->enableAttributeArray(vertexLocation);
    program->setAttributeBuffer(vertexLocation, GL_FLOAT, offset, 3, 0);

    // Offset for texture coordinate
    offset += sizeof(QVector3D) * 4;

    // Tell OpenGL programmable pipeline how to locate vertex texture coordinate data
    int texcoordLocation = program->attributeLocation("a_texcoord");
    program->enableAttributeArray(texcoordLocation);
    program->setAttributeBuffer(texcoordLocation, GL_FLOAT, offset, 2, 0);

    program->release();
    vbo->release();
    vao->release();
}

void EGLCompositorTexture_NV12::createFBO(iSource* source)
{
    m_fbo = new QOpenGLFramebufferObject(source->getSize(), QOpenGLFramebufferObject::Depth);
}

void EGLCompositorTexture_NV12::bindFBO()
{
    if(m_fbo){
        m_fbo->bind();
    }
}

void EGLCompositorTexture_NV12::releaseFBO()
{
    if(m_fbo){
        m_fbo->release();
    }
}

void EGLCompositorTexture_NV12::destroy_context()
{
    delete m_context;
    delete m_program;
    if(m_vbo){
        m_vbo->destroy();
    }
    delete m_vbo;
    if(m_vao){
        m_vao->destroy();
    }
    delete m_vao;
    delete m_fbo;
}



