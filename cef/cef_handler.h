#pragma once

#include "include/cef_app.h"
#include "include/cef_client.h"
#include "include/cef_render_handler.h"
#include "include/cef_life_span_handler.h"
#include "../common/frame_queue.h"
#include <string>

// Client handler for CEF. We implement CefClient and handlers we care about.
class CefHandler : public CefClient,
                   public CefRenderHandler,
                   public CefLifeSpanHandler {
public:
    CefHandler(FrameQueue* queue, int width, int height);

    // CefClient methods
    CefRefPtr<CefRenderHandler> GetRenderHandler() override { return this; }
    CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override { return this; }

    // CefRenderHandler methods
    void GetViewRect(CefRefPtr<CefBrowser> browser, CefRect& rect) override;
    void OnPaint(CefRefPtr<CefBrowser> browser,
                 PaintElementType type,
                 const RectList& dirtyRects,
                 const void* buffer,
                 int width,
                 int height) override;

    // CefLifeSpanHandler methods
    void OnAfterCreated(CefRefPtr<CefBrowser> browser) override;
    void OnBeforeClose(CefRefPtr<CefBrowser> browser) override;

    // Custom helper methods
    bool IsBrowserCreated() const { return browser_created_; }
    void CloseBrowser();

private:
    FrameQueue* frame_queue_;
    int width_;
    int height_;
    bool browser_created_;
    CefRefPtr<CefBrowser> browser_;

    IMPLEMENT_REFCOUNTING(CefHandler);
};

// Application initialization and loop management
class CefAppHandler : public CefApp,
                      public CefBrowserProcessHandler {
public:
    CefAppHandler() = default;

    // CefApp methods
    CefRefPtr<CefBrowserProcessHandler> GetBrowserProcessHandler() override { return this; }

    // CefBrowserProcessHandler methods
    void OnContextInitialized() override;
    
private:
    IMPLEMENT_REFCOUNTING(CefAppHandler);
};

// Global manager for high-level operations
class CefManager {
public:
    static int ExecuteSubProcess(int argc, char* argv[]);
    static bool Initialize(int argc, char* argv[]);
    static void Shutdown();
    static CefRefPtr<CefHandler> CreateOffScreenBrowser(FrameQueue* queue, const std::string& url, int width, int height);
};
