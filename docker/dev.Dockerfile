FROM ubuntu:22.04

# Prevent interactive prompts during installation
ENV DEBIAN_FRONTEND=noninteractive

# Install build tools and dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    # gRPC and Protobuf
    libgrpc++-dev \
    libprotobuf-dev \
    protobuf-compiler \
    protobuf-compiler-grpc \
    # Boost (all components)
    libboost-all-dev \
    # Google Test
    libgtest-dev \
    googletest \
    # JSON library
    nlohmann-json3-dev \
    # SSL/TLS for network operations
    libssl-dev \
    # libuv for Cassandra driver
    libuv1-dev \
    # Utilities
    curl \
    vim \
    wget \
    # Additional dependencies for building from source
    automake \
    libtool \
    && rm -rf /var/lib/apt/lists/*

# Build and install Google Test
WORKDIR /usr/src/googletest
RUN cmake . && make && make install

# Install Cassandra C/C++ driver from source
WORKDIR /tmp
RUN git clone https://github.com/datastax/cpp-driver.git && \
    cd cpp-driver && \
    mkdir build && cd build && \
    cmake .. && \
    make -j$(nproc) && \
    make install && \
    ldconfig && \
    cd ../.. && rm -rf cpp-driver

# Install cpp-httplib (header-only HTTP library)
RUN git clone https://github.com/yhirose/cpp-httplib.git && \
    cd cpp-httplib && \
    mkdir build && cd build && \
    cmake .. && \
    make install && \
    cd ../.. && rm -rf cpp-httplib

WORKDIR /workspace

# Keep container running for development
CMD ["/bin/bash"]
