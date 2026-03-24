# videoCefOverlay

`videoCefOverlay` is a high-performance video composition tool and GStreamer plugin designed to seamlessly overlay rich, dynamic web content (HTML/CSS/JS) directly onto video streams.

By embedding the **Chromium Embedded Framework (CEF)**, `videoCefOverlay` takes any modern web page—complete with CSS animations, transparent backgrounds, and JavaScript interactions—renders it off-screen, and converts it into a raw graphical frame buffer (BGRA). This buffer can then be mixed into traditional video pipelines.

## What is it used for?

This project bridges the gap between web development and video broadcast engineering. By rendering a browser view transparently over a video feed, you can achieve complex graphics with standard web technologies instead of relying on heavy native C++ graphics libraries or specialized broadcast software.

### In-Depth Use Cases

1. **Live Broadcasting and Steaming:**
   - **Lower Thirds:** Displaying speaker names, titles, and social handles.
   - **Scoreboards:** Showing real-time, data-driven sports scoreboards updated via WebSockets or APIs in JavaScript.
   - **Chat Overlays and Alerts:** Seamlessly dropping Twitch/YouTube chat or live donation alerts into OBS or a cloud-based transcoding pipeline.

2. **Automated Video Generation:**
   - Automatically rendering data-rich dynamic videos on the backend. For example, rendering daily weather reports where the data visualizations and animations are built purely in HTML/CSS.

3. **Dynamic Watermarking:**
   - Adding animated brand logos, timestamps, and active user metrics to security feeds or internal corporate streams.

## Project Architecture

The codebase yields two primary outputs:

1. **`cefsrc` (GStreamer Plugin):**
   A custom GStreamer element that acts as a video source. It fires up an off-screen CEF browser, extracts the rendered frames at your desired FPS and resolution, and outputs `video/x-raw, format=BGRA` buffers. This allows integration into any existing `gst-launch-1.0` pipeline.

2. **`overlay` (CLI Executable):**
   A standalone command-line application that takes a base MP4 video, a local HTML file, and structural coordinates, and produces a new MP4 video composed of the original video with the HTML content overlaid.

---

## How to Use the Application

We recommend building and running the project using **Docker**, as it encapsulates the huge Chromium Embedded Framework binaries, build tools, and headless X11 servers out-of-the-box.

### 1. Build the Docker Image

The `Dockerfile` provided handles downloading CEF, compiling the GStreamer plugin, and creating an execution environment.

```bash
docker build -t overlay-image .
```

> **Note on Macs**: If you are on an Apple Silicon (M1/M2/M3) Mac, you may see a warning about emulation. The Dockerfile explicitly requests an `amd64` platform because pre-built CEF Linux binaries are usually target-bound to x86_64.

### 2. Run the `overlay` CLI Tool

The Docker container's entry point is rigged to run `xvfb-run` (a virtual X11 server required by CEF) wrapped around the `overlay` executable. You can map your local directory into the container's `/data` working directory to pass in your video and HTML files.

**Assuming you have a video `input.mp4` and want to overlay `web/overlay.html`:**

```bash
docker run --rm -v $(pwd):/data overlay-image overlay \
    --video /data/input.mp4 \
    --html file:///data/web/overlay.html \
    --x 0 \
    --y 0 \
    --w 1280 \
    --h 720 \
    -o /data/output.mp4
```

#### Command-Line Arguments:
- `--video`: Path to the input video file (e.g., `.mp4`).
- `--html`: Path to the HTML overlay file. **Must be formatted as a `file://` URI** when loading local files.
- `--x` and `--y`: The X and Y coordinate offsets where the overlay should be positioned on the video.
- `--w` and `--h`: The width and height in pixels of the web overlay.
- `-o`: Path to the resulting output video file.

### 3. Customize Your Overlay

Navigate to the `web/overlay.html` file to see a basic example: it uses CSS animations and transparent backgrounds (`background-color: transparent;`). You can replace this entirely with your React, Vue, or Vanilla JS applications. Ensure your `body` tag has a transparent background to let the underlying video bleed through!
