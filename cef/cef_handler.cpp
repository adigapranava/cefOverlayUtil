#include "cef_handler.h"
#include <iostream>

CefHandler::CefHandler(FrameQueue* queue, int width, int height)
    : frame_queue_(queue), width_(width), height_(height), browser_created_(false) {}

void CefHandler::GetViewRect(CefRefPtr<CefBrowser> browser, CefRect& rect) {
    rect = CefRect(0, 0, width_, height_);
}

void CefHandler::OnPaint(CefRefPtr<CefBrowser> browser,
                         PaintElementType type,
                         const RectList& dirtyRects,
                         const void* buffer,
                         int width,
                         int height) {
    if (frame_queue_ && buffer) {
        // CEF provides BGRA 32-bit for OSR. Pass immediately to our thread-safe queue.
        frame_queue_->PushFrame(buffer, width, height);
    }
}

void CefHandler::OnAfterCreated(CefRefPtr<CefBrowser> browser) {
    browser_ = browser;
    browser_created_ = true;
}

void CefHandler::OnBeforeClose(CefRefPtr<CefBrowser> browser) {
    browser_ = nullptr;
    browser_created_ = false;
}

void CefHandler::CloseBrowser() {
    if (browser_ && browser_->GetHost()) {
        browser_->GetHost()->CloseBrowser(true);
    }
}

// CefAppHandler Implementation --------------------------------------------------

void CefAppHandler::OnContextInitialized() {
    // Context is initialized; we could do global CEF setup here if needed.
}

// CefManager Implementation -----------------------------------------------------

int CefManager::ExecuteSubProcess(int argc, char* argv[]) {
    CefMainArgs main_args(argc, argv);
    CefRefPtr<CefApp> app;
    return CefExecuteProcess(main_args, app, nullptr);
}

bool CefManager::Initialize(int argc, char* argv[]) {
    CefMainArgs main_args(argc, argv);
    CefRefPtr<CefAppHandler> app(new CefAppHandler);

    // CEF settings
    CefSettings settings;
    settings.windowless_rendering_enabled = true;
    settings.no_sandbox = true; // Important for running cleanly in Docker

    std::cout << "About to call CefInitialize..." << std::endl;
    bool success = CefInitialize(main_args, settings, app.get(), nullptr);
    std::cout << "CefInitialize returned " << success << std::endl;
    if (!success) {
        std::cerr << "Failed to initialize CEF." << std::endl;
        return false;
    }
    return true;
}

void CefManager::Shutdown() {
    CefShutdown();
}

CefRefPtr<CefHandler> CefManager::CreateOffScreenBrowser(FrameQueue* queue, const std::string& url, int width, int height) {
    CefWindowInfo window_info;
    
    // 0 means no parent window handle matching, which is fine for off-screen rendering
    window_info.SetAsWindowless(0);

    CefBrowserSettings browser_settings;
    browser_settings.windowless_frame_rate = 30; // 30 FPS targeting
    
    // Set background to transparent (ARGB format: 0x00000000 means completely clear)
    browser_settings.background_color = 0x00000000;

    CefRefPtr<CefHandler> handler(new CefHandler(queue, width, height));
    CefRefPtr<CefClient> client(handler.get());

    CefBrowserHost::CreateBrowser(window_info, client, CefString(url), browser_settings, 
                                  CefRefPtr<CefDictionaryValue>(), 
                                  CefRefPtr<CefRequestContext>());

    return handler;
}
