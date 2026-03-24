#include <iostream>
#include <string>
#include <getopt.h>
#include <gst/gst.h>
#include "../cef/cef_handler.h"

void print_usage() {
    std::cout << "Usage: overlay --video <input.mp4> --html <overlay.html> --x <x> --y <y> --w <width> --h <height> -o <output.mp4>\n";
    std::cout << "       Make sure to use file:// prefix for local HTML files.\n";
}

int main(int argc, char* argv[]) {
    // 1. Intercept CEF subprocesses (renderer, gpu, etc.) immediately!
    std::cout << "Entering main()..." << std::endl;
    int cef_exit_code = CefManager::ExecuteSubProcess(argc, argv);
    std::cout << "CefExecuteProcess returned: " << cef_exit_code << std::endl;
    if (cef_exit_code >= 0) {
        std::cout << "Exiting with subprocess code: " << cef_exit_code << std::endl;
        return cef_exit_code;
    }

    std::string video, html, output;
    int x = 0, y = 0, w = 400, h = 200;

    struct option long_options[] = {
        {"video", required_argument, 0, 'v'},
        {"html",  required_argument, 0, 'h'},
        {"x",     required_argument, 0, 'x'},
        {"y",     required_argument, 0, 'y'},
        {"w",     required_argument, 0, 'W'},
        {"h",     required_argument, 0, 'H'},
        {"o",     required_argument, 0, 'o'},
        {0, 0, 0, 0}
    };

    // getopt_long doesn't exactly match custom long opts without short equivalents if we don't handle strings correctly,
    // so let's just use manual parsing for simplicity and robustness with exact long argument names.
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--video" && i + 1 < argc) {
            video = argv[++i];
        } else if (arg == "--html" && i + 1 < argc) {
            html = argv[++i];
        } else if (arg == "--x" && i + 1 < argc) {
            x = std::stoi(argv[++i]);
        } else if (arg == "--y" && i + 1 < argc) {
            y = std::stoi(argv[++i]);
        } else if (arg == "--width" && i + 1 < argc) {
            w = std::stoi(argv[++i]);
        } else if (arg == "--height" && i + 1 < argc) {
            h = std::stoi(argv[++i]);
        } else if (arg == "-o" && i + 1 < argc) {
            output = argv[++i];
        } else {
            // Ignore unknown arguments to allow CEF specific arguments (like --no-sandbox)
        }
    }

    if (video.empty() || html.empty() || output.empty()) {
        std::cerr << "ARG PARSE FAILED!" << std::endl;
        std::cerr << "video: '" << video << "'" << std::endl;
        std::cerr << "html: '" << html << "'" << std::endl;
        std::cerr << "output: '" << output << "'" << std::endl;
        print_usage();
        return 1;
    }

    // Initialize CEF FIRST before gst_init modifies argv
    std::cout << "Calling CefManager::Initialize..." << std::endl;
    if (!CefManager::Initialize(argc, argv)) {
        std::cerr << "CEF Initialization failed." << std::endl;
        return 1;
    }
    std::cout << "CEF Initialization SUCCEEDED." << std::endl;

    // Initialize GStreamer
    std::cout << "Calling gst_init..." << std::endl;
    gst_init(&argc, &argv);
    std::cout << "gst_init SUCCEEDED." << std::endl;

    // Build GStreamer pipeline programmatically
    char pipeline_str[4096];
    snprintf(pipeline_str, sizeof(pipeline_str),
        "compositor name=comp sink_1::xpos=%d sink_1::ypos=%d ! videoconvert ! x264enc ! mp4mux ! filesink location=%s "
        "filesrc location=%s ! decodebin ! videoconvert ! queue ! comp.sink_0 "
        "cefsrc url=%s width=%d height=%d fps=30 transparent=true ! video/x-raw,format=BGRA ! videoconvert ! videoscale ! video/x-raw,width=%d,height=%d ! queue ! comp.sink_1",
        x, y, output.c_str(),
        video.c_str(),
        html.c_str(), w, h, w, h);

    GError *error = nullptr;
    GstElement *pipeline = gst_parse_launch(pipeline_str, &error);

    if (error) {
        std::cerr << "Pipeline error: " << error->message << std::endl;
        g_clear_error(&error);
        CefManager::Shutdown();
        return 1;
    }

    std::cout << "Starting overlay pipeline..." << std::endl;
    gst_element_set_state(pipeline, GST_STATE_PLAYING);

    GstBus *bus = gst_element_get_bus(pipeline);
    GstMessage *msg = gst_bus_timed_pop_filtered(bus, GST_CLOCK_TIME_NONE,
        (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_EOS));

    if (msg != nullptr) {
        GError *err;
        gchar *debug_info;

        switch (GST_MESSAGE_TYPE(msg)) {
            case GST_MESSAGE_ERROR:
                gst_message_parse_error(msg, &err, &debug_info);
                std::cerr << "Error received from element " << GST_OBJECT_NAME(msg->src) << ": " << err->message << std::endl;
                std::cerr << "Debugging information: " << (debug_info ? debug_info : "none") << std::endl;
                g_clear_error(&err);
                g_free(debug_info);
                break;
            case GST_MESSAGE_EOS:
                std::cout << "End-Of-Stream reached. Processing complete." << std::endl;
                break;
            default:
                std::cerr << "Unexpected message received." << std::endl;
                break;
        }
        gst_message_unref(msg);
    }

    gst_object_unref(bus);
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(pipeline);

    CefManager::Shutdown();
    std::cout << "Done." << std::endl;
    return 0;
}
