FROM ubuntu:24.04 AS builder

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    clang-19 \
    cmake \
    ninja-build \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt CMakePresets.json ./
COPY cmake ./cmake
COPY src ./src
COPY games ./games

RUN cmake --preset linux-clang-release \
      -DHATOGIN_BUILD_TESTS=OFF \
      -DCMAKE_C_COMPILER=clang-19 \
      -DCMAKE_CXX_COMPILER=clang++-19 \
    && cmake --build --preset linux-clang-release --target limsim_server

FROM ubuntu:24.04 AS runtime

RUN useradd --system --uid 10001 --no-create-home hatogin

WORKDIR /app
COPY --from=builder /src/build/linux-clang-release/games/limsim/server/limsim_server /app/limsim_server
COPY --from=builder /src/games/limsim/content /app/games/limsim/content

USER hatogin
EXPOSE 7777
ENTRYPOINT ["/app/limsim_server"]
