#include "OHOSOpenGLContext.h"
#include "Common/System/Display.h"
#include "Common/GPU/OpenGL/GLFeatures.h"
#include "Common/Log.h"
#include "Core/Config.h"
#include "Core/ConfigValues.h"
#include "Core/System.h"
const int EGL_RED_SIZE_DEFAULT = 8;
const int EGL_GREEN_SIZE_DEFAULT = 8;
const int EGL_BLUE_SIZE_DEFAULT = 8;
const int EGL_ALPHA_SIZE_DEFAULT = 8;

OHOSOpenGLGraphicsContext::OHOSOpenGLGraphicsContext() {
	SetGPUBackend(GPUBackend::OPENGL);
}
void OHOSOpenGLGraphicsContext::swapBufferFrame(){
    eglSwapBuffers(m_eglDisplay, m_eglSurface);
}
bool OHOSOpenGLGraphicsContext::initializeEgl(void *wnd){
    OHNativeWindow *window = static_cast<OHNativeWindow *>(wnd);
    if (nullptr == window) {
        INFO_LOG(G3D, "window is null");
        return false;
    }
    m_eglWindow = static_cast<EGLNativeWindowType>(window);
    if (nullptr == m_eglWindow) {
        INFO_LOG(G3D, "m_eglWindow is null");
        return false;
    }
    m_eglDisplay = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (EGL_TRUE != eglInitialize(m_eglDisplay, 0, 0)) {
        INFO_LOG(G3D, "m_eglWindow failed");
        return false;
    }
    EGLConfig eglConfig;
    EGLint numConfigs;
    EGLint configSpec[] = {
       EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RED_SIZE, EGL_RED_SIZE_DEFAULT, EGL_GREEN_SIZE,
       EGL_GREEN_SIZE_DEFAULT, EGL_BLUE_SIZE, EGL_BLUE_SIZE_DEFAULT, EGL_ALPHA_SIZE,
       EGL_ALPHA_SIZE_DEFAULT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
       // End.
       EGL_NONE};
    const EGLint maxConfigSize = 1;
    if (!eglChooseConfig(m_eglDisplay, configSpec, &eglConfig, maxConfigSize, &numConfigs)) {
        return false;
    }
    m_eglSurface = eglCreateWindowSurface(m_eglDisplay, eglConfig, m_eglWindow, nullptr);
    if (m_eglSurface == EGL_NO_SURFACE) {
        INFO_LOG(G3D, "eglCreateWindowSurface failed");
        return false;
    }
    const EGLint ctxAttr[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
    m_eglContext = eglCreateContext(m_eglDisplay, eglConfig, EGL_NO_CONTEXT, ctxAttr);
    if (m_eglContext == EGL_NO_CONTEXT) {
        INFO_LOG(G3D, "eglCreateContext failed");
        return false;
    }
    if (EGL_TRUE != eglMakeCurrent(m_eglDisplay, m_eglSurface, m_eglSurface, m_eglContext)) {
        INFO_LOG(G3D, "eglMakeCurrent failed");
        return false;
    }
    return true;
}
bool OHOSOpenGLGraphicsContext::InitFromRenderThread(void *wnd, int desiredBackbufferSizeX, int desiredBackbufferSizeY, int backbufferFormat, int androidVersion) {
	INFO_LOG(G3D, "OHOSOpenGLGraphicsContext::InitFromRenderThread");
	if (!CheckGLExtensions()) {
		ERROR_LOG(G3D, "CheckGLExtensions failed - not gonna attempt starting up.");
		state_ = GraphicsContextState::FAILED_INIT;
		return false;
	}

	// OpenGL handles rotated rendering in the driver.
	g_display.rotation = DisplayRotation::ROTATE_0;
	g_display.rot_matrix.setIdentity();

	draw_ = Draw::T3DCreateGLContext(false);  // Can't fail
	renderManager_ = (GLRenderManager *)draw_->GetNativeObject(Draw::NativeObject::RENDER_MANAGER);
	renderManager_->SetInflightFrames(g_Config.iInflightFrames);

	if (!draw_->CreatePresets()) {
		// This can't really happen now that compilation is async - they're only really queued for compile here.
		_assert_msg_(false, "Failed to compile preset shaders");
		state_ = GraphicsContextState::FAILED_INIT;
		return false;
	}
	state_ = GraphicsContextState::INITIALIZED;
	return true;
}

void OHOSOpenGLGraphicsContext::ShutdownFromRenderThread() {
	INFO_LOG(G3D, "OHOSOpenGLGraphicsContext::Shutdown");
	renderManager_ = nullptr;  // owned by draw_.
	delete draw_;
	draw_ = nullptr;
	state_ = GraphicsContextState::SHUTDOWN;
}
