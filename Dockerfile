FROM ubuntu:24.04

RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    gcc libc6-dev make binutils valgrind libc6-dbg time python3 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /work
