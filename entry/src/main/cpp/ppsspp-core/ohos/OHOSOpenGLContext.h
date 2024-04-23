#pragma once

#include "OHOSGraphicsContext.h"
#include "Common/GPU/OpenGL/GLRenderManager.h"
#include "Common/GPU/thin3d_create.h"
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>

class OHOSOpenGLGraphicsContext : public OHOSGraphicsContext {
public:
	OHOSOpenGLGraphicsContext();
	~OHOSOpenGLGraphicsContext() { delete draw_; }

	// This performs the actual initialization,
	bool InitFromRenderThread(void *wnd, int desiredBackbufferSizeX, int desiredBackbufferSizeY, int backbufferFormat, int androidVersion) override;

	void ShutdownFromRenderThread() override;
    void initializeEgl(void *wnd);
	void Shutdown() override {}
	void Resize() override {}

	Draw::DrawContext *GetDrawContext() override {
		return draw_;
	}

	void ThreadStart() override {
		renderManager_->ThreadStart(draw_);
	}

	bool ThreadFrame() override {
		return renderManager_->ThreadFrame();
	}

	void BeginAndroidShutdown() override {
		renderManager_->SetSkipGLCalls();
	}

	void ThreadEnd() override {
		renderManager_->ThreadEnd();
	}

	void StopThread() override {
		renderManager_->StopThread();
	}
    
    void swapBufferFrame();

private:
    EGLNativeWindowType m_eglWindow;
    EGLConfig m_eglConfig = EGL_NO_CONFIG_KHR;
    EGLContext m_eglContext = EGL_NO_CONTEXT;
	Draw::DrawContext *draw_ = nullptr;
	GLRenderManager *renderManager_ = nullptr;
};

