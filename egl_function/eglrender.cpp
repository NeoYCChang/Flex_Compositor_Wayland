#include "eglrender.h"

EGLRender::EGLRender(iEssentialRenderingTools* renderTool, QOpenGLContext *share, bool isNeedtoImage, QObject *parent)
    : QObject(parent), m_renderTool(renderTool), m_isNeedtoImage(isNeedtoImage)
{
    init(m_renderTool, share);
}

EGLRender::~EGLRender()
{
    QMetaObject::invokeMethod(this, "destroy_context", Qt::QueuedConnection);
    if(m_thread){
        m_thread->requestInterruption();
        m_thread->quit();         // Asks event loop to exit (if you use one)
        m_thread->wait();         // Blocks until thread exits
    }
    delete m_thread;
    dlclose(m_handle);
    m_handle = nullptr;
    m_auo_draw = nullptr;
}

void EGLRender::render_async()
{
    if(m_isInit){
        QMetaObject::invokeMethod(this, "render", Qt::QueuedConnection);
    }
}

void EGLRender::render()
{
    if (!m_context->makeCurrent(m_renderTool->getSurface()))
        return;

    QOpenGLFunctions *f = m_context->functions();
    f->glViewport(0, 0, m_renderTool->getSize().width(), m_renderTool->getSize().height());
    f->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    f->glClearColor(.4f, .7f, .1f, 0.5f);

    GLenum currentTarget = GL_TEXTURE_2D;
    f->glEnable(GL_BLEND);
    f->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    bindFBO();

    GLuint textureid = m_renderTool->getSource()->getEGLTexture();
    if(m_auo_draw){
        AUOTexture tex = { .textureID = textureid, 
            .width = m_renderTool->getSource()->getSize().width() , 
            .height = m_renderTool->getSource()->getSize().height() };
        m_auo_draw(tex, m_renderTool->getSize().width(), m_renderTool->getSize().height());
    }
    else{
        m_program->bind();
        m_vao->bind();

        glBindTexture(GL_TEXTURE_2D, textureid);
        f->glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        m_program->release();
        m_vao->release();
    }

    swapToSurface();
    releaseFBO();
    f->glFinish();
    notifyImageReady();
}

void EGLRender::init(iEssentialRenderingTools* renderTool, QOpenGLContext *share)
{
    m_context = new QOpenGLContext();
    m_context->setShareContext(share);
    m_context->setFormat(renderTool->getFormat());
    m_context->create();

    m_thread = new QThread();
    m_context->moveToThread(m_thread);
    this->moveToThread(m_thread);

    connect(m_thread, &QThread::started, this, [=]() {
        if (!m_context->makeCurrent(renderTool->getSurface()))
            return;
        QOpenGLFunctions *f = m_context->functions();
        f->glClearColor(0.0f, 0.1f, 0.25f, 1.0f);
        f->glViewport(0, 0, renderTool->getSize().width(), renderTool->getSize().height());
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
            "uniform sampler2D u_texture;\n"
            "varying vec2 v_texcoord;\n"
            "void main() {\n"
            "   gl_FragColor = texture2D(u_texture, vec2(v_texcoord.x, 1.0 - v_texcoord.y));\n"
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
        m_program->release();
        setNormalMode(renderTool, m_program, m_vbo, m_vao);
        createFBO(renderTool);
        m_isInit = true;
        init_dll();
        render_init();
    });

    m_thread->start();
}

void EGLRender::init_dll()
{
    QString appDir = QCoreApplication::applicationDirPath();
    QString iniPath = QDir(appDir).filePath("flexCompositor.ini");
    QSettings settings(iniPath, QSettings::IniFormat);
    QString libPath = settings.value("env/libDraw", "").toString();

    if (libPath.isEmpty()) {
        qDebug() << "libDraw path not found in flexCompositor.ini";
        return;
    }

    qDebug() << "Loading lib from:" << libPath;

    m_handle = dlopen(libPath.toLocal8Bit().data(), RTLD_LAZY);
    if (!m_handle) {
        qDebug() << "dlopen error: " << dlerror() << "\n";
        return;
    }
    m_auo_draw = (AUO_Draw)dlsym(m_handle, "auo_draw");

    if (!m_auo_draw) {
        qDebug() << "dlsym error: " << dlerror() << "\n";
        dlclose(m_handle);
        return;
    }
}

void EGLRender::render_init()
{
    if (!m_context->makeCurrent(m_renderTool->getSurface()))
        return;

    QOpenGLFunctions *f = m_context->functions();
    f->glViewport(0, 0, m_renderTool->getSize().width(), m_renderTool->getSize().height());
    f->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    f->glClearColor(.4f, .7f, .1f, 0.5f);

    GLenum currentTarget = GL_TEXTURE_2D;
    f->glEnable(GL_BLEND);
    f->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    bindFBO();

    GLuint textureid = m_renderTool->getSource()->getEGLTexture();
    if(m_auo_draw){
        AUOTexture tex = { .textureID = textureid, 
            .width = m_renderTool->getSource()->getSize().width() , 
            .height = m_renderTool->getSource()->getSize().height() };
        m_auo_draw(tex, m_renderTool->getSize().width(), m_renderTool->getSize().height());
    }
    else{
        m_program->bind();
        m_vao->bind();

        glBindTexture(GL_TEXTURE_2D, textureid);
        f->glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        m_program->release();
        m_vao->release();
    }
    swapToSurface();
    releaseFBO();
    notifyImageReady();
}

void EGLRender::setNormalMode(iEssentialRenderingTools* renderTool, QOpenGLShaderProgram*& program, QOpenGLBuffer*& vbo, QOpenGLVertexArrayObject*& vao)
{
    createVBO(renderTool, vbo);
    createVAO(program, vbo ,vao);
}

void EGLRender::createVBO(iEssentialRenderingTools* renderTool, QOpenGLBuffer*& vbo)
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

    EGLHelper::TextureCropSize* textureCropSize = renderTool->getTextureCropSize();

    float left = (float)textureCropSize->crop.x() / textureCropSize->textureSize.width();
    float top = (float)textureCropSize->crop.y() / textureCropSize->textureSize.height();
    float right = (float)(textureCropSize->crop.x() + textureCropSize->crop.width()) / textureCropSize->textureSize.width();
    float bottom = (float)(textureCropSize->crop.y() + textureCropSize->crop.height()) / textureCropSize->textureSize.height();

    texcoord[0] = QVector2D(left, top);texcoord[1] = QVector2D(left, bottom);
    texcoord[2] = QVector2D(right, top);texcoord[3] = QVector2D(right, bottom);

    vbo = new QOpenGLBuffer;
    vbo->create();
    vbo->bind();
    vbo->allocate(vertices.data(),sizeof(QVector3D)*4 + sizeof(QVector2D)*4);
    vbo->write(sizeof(QVector3D)*4, texcoord.data(), sizeof(QVector2D)*4);

    vbo->release();
}

void EGLRender::createVAO(QOpenGLShaderProgram*& program, QOpenGLBuffer*& vbo, QOpenGLVertexArrayObject*& vao)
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

void EGLRender::createFBO(iEssentialRenderingTools* renderTool)
{
    if(m_isNeedtoImage){
        m_fbo = new QOpenGLFramebufferObject(renderTool->getSize(), QOpenGLFramebufferObject::Depth);
    }
}

void EGLRender::bindFBO()
{
    if(m_fbo){
        m_fbo->bind();
    }
}

void EGLRender::releaseFBO()
{
    if(m_fbo){
        m_fbo->release();
    }
}

void EGLRender::swapToSurface()
{
    if(!m_fbo){
        m_context->swapBuffers(m_renderTool->getSurface());
    }
}

void EGLRender::notifyImageReady()
{
    //qDebug() << "[render] Current thread:" << QThread::currentThread();
    if(m_fbo){
        emit imageReady(m_fbo->toImage());
    }
}

void EGLRender::destroy_context()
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



