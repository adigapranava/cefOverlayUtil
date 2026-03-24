FROM --platform=linux/amd64 ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

# Install dependencies for GStreamer and CEF compilation
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    wget \
    tar \
    pkg-config \
    libgstreamer1.0-dev \
    libgstreamer-plugins-base1.0-dev \
    gstreamer1.0-plugins-base \
    gstreamer1.0-plugins-good \
    gstreamer1.0-plugins-bad \
    gstreamer1.0-plugins-ugly \
    gstreamer1.0-libav \
    gstreamer1.0-tools \
    libglib2.0-0 \
    libglib2.0-dev \
    libnss3 \
    libatk1.0-0 \
    libatk-bridge2.0-0 \
    libcups2 \
    libdrm2 \
    libxkbcommon0 \
    libxcomposite1 \
    libxdamage1 \
    libxfixes3 \
    libxrandr2 \
    libgbm1 \
    libasound2 \
    libpango-1.0-0 \
    libcairo2 \
    xvfb \
    libx11-dev \
    ffmpeg \
    && rm -rf /var/lib/apt/lists/*

# Download CEF (146 Standard Linux64)
ENV CEF_VERSION="cef_binary_146.0.6+g68649e2+chromium-146.0.7680.154_linux64"
ENV CEF_URL="https://cef-builds.spotifycdn.com/cef_binary_146.0.6%2Bg68649e2%2Bchromium-146.0.7680.154_linux64.tar.bz2"
RUN wget -q "${CEF_URL}" -O /tmp/cef.tar.bz2 \
    && tar -xjf /tmp/cef.tar.bz2 -C /opt \
    && mv /opt/${CEF_VERSION} /opt/cef \
    && rm /tmp/cef.tar.bz2

WORKDIR /app
COPY . /app

# Build the project
RUN ln -sf /opt/cef/Resources/* /opt/cef/Release/ && \
    mkdir build && cd build && \
    cmake .. -DCEF_ROOT=/opt/cef && \
    make gstcefsrc overlay -j$(nproc) && \
    ln -sf /opt/cef/Release/* /app/build/

# Make the plugin discoverable by GStreamer
ENV GST_PLUGIN_PATH=/app/build
# Make CEF binaries discoverable (libcef.so etc)
ENV LD_LIBRARY_PATH=/opt/cef/Release
ENV PATH=/app/build:$PATH

WORKDIR /data

# CEF requires an X server environment even for Off-Screen Rendering on Linux usually.
# Use xvfb-run to provide a virtual X server automatically.
RUN echo '#!/bin/bash\nxvfb-run -a -s "-screen 0 1280x720x24" "$@"' > /entrypoint.sh \
    && chmod +x /entrypoint.sh

ENTRYPOINT ["/entrypoint.sh"]
CMD ["overlay"]
