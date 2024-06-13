#include "OHOSOpenGLContext.h"
#include "Common/System/Display.h"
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
   
}
bool OHOSOpenGLGraphicsContext::InitFromRenderThread(void *wnd, int desiredBackbufferSizeX, int desiredBackbufferSizeY, int backbufferFormat, int androidVersion) {
	
	return true;
}

void OHOSOpenGLGraphicsContext::ShutdownFromRenderThread() {
	INFO_LOG(G3D, "OHOSOpenGLGraphicsContext::Shutdown");
	renderManager_ = nullptr;  // owned by draw_.
	delete draw_;
	draw_ = nullptr;
	state_ = GraphicsContextState::SHUTDOWN;
}
