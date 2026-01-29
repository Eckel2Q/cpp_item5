# Development environment for Qt6 C++ application
FROM ubuntu:22.04

# Prevent interactive prompts during package installation
ENV DEBIAN_FRONTEND=noninteractive

# Install build dependencies and Qt6
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    qt6-base-dev \
    qt6-base-dev-tools \
    libqt6widgets6 \
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    xvfb \
    x11vnc \
    && rm -rf /var/lib/apt/lists/*

# Set up working directory
WORKDIR /workspace

# Copy project files
COPY . /workspace/

# Environment for Qt
ENV QT_QPA_PLATFORM=offscreen
ENV DISPLAY=:99

# Default to bash shell for development
CMD ["/bin/bash"]