FROM debian:12.12-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential cmake git ca-certificates pkg-config libpqxx-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY backend/CMakeLists.txt backend/
# CMake requires main.cpp at configure time. Fetch dependencies before copying the real source.
RUN touch backend/main.cpp && cmake -S backend -B build -DCMAKE_BUILD_TYPE=Release
COPY backend/main.cpp backend/
RUN cmake --build build --parallel 2

FROM debian:12.12-slim
RUN apt-get update && apt-get install -y --no-install-recommends libpqxx-6.4 curl \
    && rm -rf /var/lib/apt/lists/* \
    && groupadd --gid 10001 wishlist \
    && useradd --uid 10001 --gid wishlist --no-create-home wishlist
COPY --from=build /src/build/wishlist_backend /usr/local/bin/wishlist_backend
COPY frontend/ /src/frontend/
USER wishlist
EXPOSE 8080
HEALTHCHECK --interval=5s --timeout=4s --start-period=15s --retries=5 \
    CMD curl -fsS --max-time 3 "http://127.0.0.1:${APP_PORT:-8080}/api/items" >/dev/null || exit 1
CMD ["/usr/local/bin/wishlist_backend"]
